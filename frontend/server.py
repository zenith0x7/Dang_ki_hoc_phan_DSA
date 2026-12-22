#!/usr/bin/env python3
"""Local HTTP bridge connecting frontend/ UI directly to the C++17 registration_cli engine.

Zero external dependencies (Python standard library only).
All business logic, custom DSA operations, and CSV persistence run inside registration_cli.
Adds:
  - Auto-save CSV after mutating commands (no manual Load/Save CSV buttons needed in UI)
  - Two-way Special Enrollment request queue (/api/special-requests) for Student -> PDT approval
  - Safe Delete Class endpoint (/api/delete-class) for PDT synced via C++ reload
"""

import csv
import json
import os
import subprocess
import sys
import threading
import time
from datetime import datetime
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parent.parent
FRONTEND_DIR = Path(__file__).resolve().parent
REQUESTS_FILE = FRONTEND_DIR / "special_requests.json"

MUTATING_ACTIONS = {
    "register", "drop", "transfer", "withdraw", "special", "capacity", "open"
}
SUCCESS_STATUSES = {
    "OK", "ENROLLED", "WAITLISTED", "DROPPED", "TRANSFERRED",
    "ENROLLED_SPECIAL", "CAPACITY_UPDATED", "CLASS_CREATED", "LEFT_WAITLIST"
}


def find_cli_binary() -> Path:
    candidates = [
        ROOT_DIR / "build" / "registration_cli.exe",
        ROOT_DIR / "build" / "registration_cli",
        ROOT_DIR / "build-bench" / "registration_cli.exe",
        ROOT_DIR / "build-bench" / "registration_cli",
        ROOT_DIR / "build" / "Release" / "registration_cli.exe",
        ROOT_DIR / "build" / "Debug" / "registration_cli.exe",
    ]
    for path in candidates:
        if path.is_file():
            return path
    raise FileNotFoundError(
        "Khong tim thay registration_cli. Hay build truoc: cmake --build build -j"
    )


def quote_arg(val: str) -> str:
    s = str(val).replace('"', "").replace("\r", " ").replace("\n", " ")
    if not s or any(ch in s for ch in (" ", "\t")):
        return f'"{s}"'
    return s


class RequestStore:
    """Thread-safe JSON persistence for Student -> PDT special enrollment requests."""

    def __init__(self, path: Path):
        self.path = path
        self.lock = threading.Lock()
        self.items = self._load()

    def _load(self) -> list:
        if not self.path.is_file():
            return []
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
            return data if isinstance(data, list) else []
        except Exception:
            return []

    def _save(self):
        self.path.write_text(
            json.dumps(self.items, ensure_ascii=False, indent=2),
            encoding="utf-8",
        )

    def list_all(self) -> list:
        with self.lock:
            return list(self.items)

    def create(self, student_id: str, student_name: str, class_id: str, course_id: str, course_name: str, reason: str) -> dict:
        with self.lock:
            # Prevent duplicate pending request for same student + class
            for r in self.items:
                if r["student_id"] == student_id and r["class_id"] == class_id and r["status"] == "PENDING":
                    return {"duplicate": True, "item": r}
            next_id = max((int(r.get("id", 0)) for r in self.items), default=0) + 1
            item = {
                "id": next_id,
                "student_id": student_id,
                "student_name": student_name,
                "class_id": class_id,
                "course_id": course_id,
                "course_name": course_name,
                "reason": reason.strip(),
                "status": "PENDING",
                "created_at": datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
                "resolved_at": "",
                "pdt_note": "",
            }
            self.items.insert(0, item)
            self._save()
            return {"duplicate": False, "item": item}

    def update_status(self, req_id: int, status: str, note: str = ""):
        with self.lock:
            for r in self.items:
                if int(r.get("id", -1)) == req_id:
                    r["status"] = status
                    r["resolved_at"] = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                    r["pdt_note"] = note
                    self._save()
                    return r
            return None

    def get(self, req_id: int):
        with self.lock:
            for r in self.items:
                if int(r.get("id", -1)) == req_id:
                    return dict(r)
            return None

    def remove_for_class(self, class_id: str):
        with self.lock:
            before = len(self.items)
            self.items = [r for r in self.items if r.get("class_id") != class_id]
            if len(self.items) != before:
                self._save()


class CppEngineBridge:
    """Maintains a single persistent C++ registration_cli --json subprocess (atomic per GD4)."""

    def __init__(self, bin_path: Path, data_dir: Path):
        self.bin_path = bin_path
        self.data_dir = data_dir
        self.lock = threading.Lock()
        self.proc = None
        self._start()

    def _start(self):
        self.proc = subprocess.Popen(
            [str(self.bin_path), str(self.data_dir), "--json"],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            errors="replace",
            bufsize=1,
            cwd=str(ROOT_DIR),
        )
        ready_line = self.proc.stdout.readline()
        if not ready_line:
            err = self.proc.stderr.read()
            raise RuntimeError(f"C++ engine exited early: {err}")
        ready = json.loads(ready_line)
        if ready.get("status") != "READY":
            raise RuntimeError(f"C++ engine failed startup: {ready}")

    def _send_locked(self, cmd_line: str) -> dict:
        if self.proc is None or self.proc.poll() is not None:
            self._start()
        t0 = time.perf_counter()
        self.proc.stdin.write(cmd_line.strip() + "\n")
        self.proc.stdin.flush()
        out_line = self.proc.stdout.readline()
        elapsed_ms = round((time.perf_counter() - t0) * 1000.0, 3)
        if not out_line:
            return {"status": "ERROR", "message": "Mat ket noi toi loi C++", "elapsed_ms": elapsed_ms}
        try:
            data = json.loads(out_line)
        except json.JSONDecodeError as exc:
            data = {"status": "ERROR", "message": f"JSON parse error: {exc}", "raw": out_line}
        data["_cmd"] = cmd_line.strip()
        data["_elapsed_ms"] = elapsed_ms
        return data

    def send_command(self, cmd_line: str, auto_save: bool = False) -> dict:
        with self.lock:
            res = self._send_locked(cmd_line)
            if auto_save and res.get("status") in SUCCESS_STATUSES:
                self._send_locked("save")
            return res

    def delete_class(self, class_id: str) -> dict:
        """Delete a class from CSV persistence (classes.csv + enrollments.csv) and reload C++ RAM."""
        cid = class_id.strip().upper()
        if not cid:
            return {"status": "INVALID_INPUT", "message": "Mã lớp không hợp lệ."}
        with self.lock:
            # First flush current RAM state to CSV so no recent changes are lost
            self._send_locked("save")

            classes_csv = self.data_dir / "classes.csv"
            enroll_csv = self.data_dir / "enrollments.csv"

            # Filter out class_id from classes.csv
            with classes_csv.open("r", encoding="utf-8-sig", newline="") as f:
                rows = list(csv.reader(f))
            if not rows:
                return {"status": "ERROR", "message": "Tệp classes.csv rỗng."}
            header, body = rows[0], rows[1:]
            new_body = [r for r in body if not (r and r[0].strip().upper() == cid)]
            if len(new_body) == len(body):
                return {"status": "CLASS_NOT_FOUND", "message": f"Không tìm thấy lớp {cid}."}

            with classes_csv.open("w", encoding="utf-8", newline="") as f:
                w = csv.writer(f)
                w.writerow(header)
                w.writerows(new_body)

            # Remove any enrollment/waitlist rows belonging to the deleted class
            removed_enr = 0
            if enroll_csv.is_file():
                with enroll_csv.open("r", encoding="utf-8-sig", newline="") as f:
                    erows = list(csv.reader(f))
                if erows:
                    ehdr, ebody = erows[0], erows[1:]
                    # class_id is column index 2 (record_type, student_id, class_id, ...)
                    new_ebody = [r for r in ebody if not (len(r) > 2 and r[2].strip().upper() == cid)]
                    removed_enr = len(ebody) - len(new_ebody)
                    with enroll_csv.open("w", encoding="utf-8", newline="") as f:
                        w = csv.writer(f)
                        w.writerow(ehdr)
                        w.writerows(new_ebody)

            # Reload C++ engine from updated CSV files
            reloaded = self._send_locked("reload")
            if reloaded.get("status") != "OK":
                return {"status": "ERROR", "message": f"Đã xóa lớp nhưng lỗi nạp lại: {reloaded.get('message', '')}"}

            return {
                "status": "CLASS_DELETED",
                "class_id": cid,
                "removed_enrollments": removed_enr,
                "message": f"Đã xóa lớp {cid}" + (f" (gỡ {removed_enr} lượt đăng ký/chờ liên quan)." if removed_enr else "."),
                "_cmd": f"delete-class {cid} + reload",
                "_elapsed_ms": reloaded.get("_elapsed_ms", 0),
            }

    def close(self):
        with self.lock:
            if self.proc and self.proc.poll() is None:
                try:
                    self.proc.stdin.write("quit\n")
                    self.proc.stdin.flush()
                    self.proc.wait(timeout=2)
                except Exception:
                    self.proc.kill()


ENGINE: CppEngineBridge = None  # type: ignore
REQ_STORE: RequestStore = None  # type: ignore


def build_command_from_payload(payload: dict) -> tuple[str, str]:
    action = str(payload.get("action", "")).strip().lower()
    args = payload.get("args", [])
    allowed = {
        "overview", "reload", "class", "student", "filter", "register", "drop",
        "transfer", "suggest", "rank", "withdraw", "prefix", "special",
        "capacity", "open", "save",
    }
    if action not in allowed:
        raise ValueError(f"Lenh khong ho tro: {action}")
    parts = [action] + [quote_arg(a) for a in args]
    return action, " ".join(parts)


class FrontendHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(FRONTEND_DIR), **kwargs)

    def log_message(self, format, *args):
        pass

    def _send_json(self, obj: dict, code: int = HTTPStatus.OK):
        raw = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(raw)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(raw)

    def _read_json_body(self) -> dict:
        length = int(self.headers.get("Content-Length", "0"))
        body = self.rfile.read(length).decode("utf-8", errors="replace")
        return json.loads(body) if body else {}

    def do_GET(self):
        if self.path == "/api/overview":
            self._send_json(ENGINE.send_command("overview"))
            return
        if self.path == "/api/special-requests":
            self._send_json({"status": "OK", "items": REQ_STORE.list_all()})
            return
        if self.path == "/" or self.path.startswith("/?"):
            self.path = "/index.html"
        super().do_GET()

    def do_POST(self):
        if self.path == "/api/cmd":
            try:
                payload = self._read_json_body()
                action, cmd_line = build_command_from_payload(payload)
            except Exception as exc:
                self._send_json({"status": "INVALID_INPUT", "message": str(exc)}, HTTPStatus.BAD_REQUEST)
                return
            result = ENGINE.send_command(cmd_line, auto_save=(action in MUTATING_ACTIONS))
            self._send_json(result)
            return

        if self.path == "/api/special-requests":
            try:
                payload = self._read_json_body()
                sid = str(payload.get("student_id", "")).strip()
                sname = str(payload.get("student_name", "")).strip()
                cid = str(payload.get("class_id", "")).strip()
                course_id = str(payload.get("course_id", "")).strip()
                course_name = str(payload.get("course_name", "")).strip()
                reason = str(payload.get("reason", "")).strip()
                if not sid or not cid or not reason:
                    self._send_json({"status": "MISSING_REASON", "message": "Vui lòng nhập đầy đủ lý do xin đặc cách."}, HTTPStatus.BAD_REQUEST)
                    return
                res = REQ_STORE.create(sid, sname, cid, course_id, course_name, reason)
                if res["duplicate"]:
                    self._send_json({"status": "ALREADY_REQUESTED", "message": f"Bạn đã gửi yêu cầu đặc cách cho lớp {cid} và đang chờ Phòng Đào tạo duyệt.", "item": res["item"]})
                else:
                    self._send_json({"status": "REQUEST_SENT", "message": f"Đã gửi yêu cầu đặc cách lớp {cid} tới Phòng Đào tạo.", "item": res["item"]})
            except Exception as exc:
                self._send_json({"status": "ERROR", "message": str(exc)}, HTTPStatus.BAD_REQUEST)
            return

        if self.path == "/api/special-requests/resolve":
            try:
                payload = self._read_json_body()
                req_id = int(payload.get("id", -1))
                decision = str(payload.get("decision", "")).strip().upper()
                note = str(payload.get("note", "")).strip()
                req = REQ_STORE.get(req_id)
                if not req:
                    self._send_json({"status": "NOT_FOUND", "message": "Không tìm thấy yêu cầu đặc cách."}, HTTPStatus.NOT_FOUND)
                    return
                if decision == "REJECT":
                    updated = REQ_STORE.update_status(req_id, "REJECTED", note or "Phòng Đào tạo từ chối yêu cầu.")
                    self._send_json({"status": "REQUEST_REJECTED", "message": f"Đã từ chối yêu cầu đặc cách lớp {req['class_id']} của {req['student_id']}.", "item": updated})
                    return
                if decision == "APPROVE":
                    cmd = f"special {quote_arg(req['student_id'])} {quote_arg(req['class_id'])} {quote_arg(req['reason'])}"
                    cpp_res = ENGINE.send_command(cmd, auto_save=True)
                    if cpp_res.get("status") == "ENROLLED_SPECIAL":
                        REQ_STORE.update_status(req_id, "APPROVED", note or "Đã duyệt và ghi danh đặc cách.")
                    else:
                        REQ_STORE.update_status(req_id, "FAILED", cpp_res.get("message", cpp_res.get("status", "")))
                    self._send_json(cpp_res)
                    return
                self._send_json({"status": "INVALID_INPUT", "message": "Quyết định không hợp lệ."}, HTTPStatus.BAD_REQUEST)
            except Exception as exc:
                self._send_json({"status": "ERROR", "message": str(exc)}, HTTPStatus.BAD_REQUEST)
            return

        if self.path == "/api/delete-class":
            try:
                payload = self._read_json_body()
                cid = str(payload.get("class_id", "")).strip()
                res = ENGINE.delete_class(cid)
                if res.get("status") == "CLASS_DELETED":
                    REQ_STORE.remove_for_class(cid.upper())
                self._send_json(res)
            except Exception as exc:
                self._send_json({"status": "ERROR", "message": str(exc)}, HTTPStatus.BAD_REQUEST)
            return

        self._send_json({"status": "ERROR", "message": "Not found"}, HTTPStatus.NOT_FOUND)


def main():
    global ENGINE, REQ_STORE
    port = int(os.environ.get("PORT", "8080"))
    data_dir = Path(sys.argv[1]) if len(sys.argv) >= 2 else (ROOT_DIR / "data" / "sample")
    bin_path = find_cli_binary()

    ENGINE = CppEngineBridge(bin_path, data_dir)
    REQ_STORE = RequestStore(REQUESTS_FILE)
    server = ThreadingHTTPServer(("127.0.0.1", port), FrontendHandler)
    print(f"[DSA Nhom 3] C++ Engine: {bin_path}")
    print(f"[DSA Nhom 3] CSV Data  : {data_dir}")
    print(f"[DSA Nhom 3] Web UI    : http://127.0.0.1:{port}")
    print("Nhan Ctrl+C de dung server.", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
        ENGINE.close()


if __name__ == "__main__":
    main()
