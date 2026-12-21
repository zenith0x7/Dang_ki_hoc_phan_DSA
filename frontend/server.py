#!/usr/bin/env python3
"""Local HTTP bridge connecting frontend/ UI directly to the C++17 registration_cli engine.

Zero external dependencies (Python standard library only).
All business logic, custom DSA operations, and CSV persistence run inside registration_cli.
"""

import json
import os
import subprocess
import sys
import threading
import time
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parent.parent
FRONTEND_DIR = Path(__file__).resolve().parent


def find_cli_binary() -> Path:
    candidates = [
        ROOT_DIR / "build" / "registration_cli.exe",
        ROOT_DIR / "build" / "registration_cli",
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


class CppEngineBridge:
    """Maintains a single persistent C++ registration_cli --json subprocess (atomic per GĐ4)."""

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

    def send_command(self, cmd_line: str) -> dict:
        with self.lock:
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


def build_command_from_payload(payload: dict) -> str:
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
    return " ".join(parts)


class FrontendHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(FRONTEND_DIR), **kwargs)

    def log_message(self, format, *args):
        # Keep console output concise.
        pass

    def _send_json(self, obj: dict, code: int = HTTPStatus.OK):
        raw = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(raw)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(raw)

    def do_GET(self):
        if self.path == "/api/overview":
            self._send_json(ENGINE.send_command("overview"))
            return
        if self.path == "/" or self.path.startswith("/?"):
            self.path = "/index.html"
        super().do_GET()

    def do_POST(self):
        if self.path != "/api/cmd":
            self._send_json({"status": "ERROR", "message": "Not found"}, HTTPStatus.NOT_FOUND)
            return
        length = int(self.headers.get("Content-Length", "0"))
        body = self.rfile.read(length).decode("utf-8", errors="replace")
        try:
            payload = json.loads(body) if body else {}
            cmd_line = build_command_from_payload(payload)
        except Exception as exc:
            self._send_json({"status": "INVALID_INPUT", "message": str(exc)}, HTTPStatus.BAD_REQUEST)
            return
        result = ENGINE.send_command(cmd_line)
        self._send_json(result)


def main():
    global ENGINE
    port = int(os.environ.get("PORT", "8080"))
    data_dir = Path(sys.argv[1]) if len(sys.argv) >= 2 else (ROOT_DIR / "data" / "sample")
    bin_path = find_cli_binary()

    ENGINE = CppEngineBridge(bin_path, data_dir)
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
