// Pure presentation layer calling the C++17 DSA Core via /api/cmd (no business logic in JS).

const state = {
  overview: null,
  activeStudentId: "",
  studentProfile: null,
  waitlistRanks: {},
  displayedClasses: [],
  filterActive: false,
  logs: [],
  transferCtx: null,
};

const $ = (id) => document.getElementById(id);

function esc(s) {
  return String(s ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function statusTone(status) {
  if (["OK", "FOUND", "ENROLLED", "DROPPED", "TRANSFERRED", "ENROLLED_SPECIAL",
       "CAPACITY_UPDATED", "CLASS_CREATED", "RANK", "LEFT_WAITLIST"].includes(status)) {
    return "ok";
  }
  if (["WAITLISTED", "NO_MATCH"].includes(status)) return "warn";
  return "err";
}

function badgeClass(status) {
  const t = statusTone(status);
  return t === "ok" ? "badge-ok" : t === "warn" ? "badge-warn" : "badge-err";
}

async function runCmd(action, args = [], recordLog = true) {
  const res = await fetch("/api/cmd", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ action, args }),
  });
  const data = await res.json();
  if (recordLog) {
    state.logs.unshift({
      time: new Date().toLocaleTimeString("vi-VN"),
      cmd: data._cmd || `${action} ${args.join(" ")}`.trim(),
      ms: data._elapsed_ms ?? 0,
      status: data.status || "OK",
      payload: data,
    });
    if (state.logs.length > 80) state.logs.pop();
    renderLogs();
  }
  return data;
}

function showFeedback(res, contextAction = "") {
  const banner = $("feedbackBanner");
  const tone = statusTone(res.status);
  banner.className = `feedback tone-${tone}`;
  $("feedbackStatus").className = `badge ${badgeClass(res.status)}`;
  $("feedbackStatus").textContent = res.status;
  $("feedbackMessage").textContent = res.message || contextAction;

  const details = [];
  if (res.seq_no > 0 && res.status === "WAITLISTED") {
    details.push(`<code>seq_no=${res.seq_no}</code> · Thứ hạng hiện tại: <strong>${res.rank}/${res.waitlist_total}</strong>`);
  }
  if (res.removed_waitlist_class_id) {
    details.push(`Đã tự động gỡ mục chờ tại lớp <code>${esc(res.removed_waitlist_class_id)}</code> (không kích hoạt đôn).`);
  }
  if (res.status === "CLASS_CREATED") {
    details.push(`Số lớp mở mới của học phần (<code>open_class_count</code>): <strong>${res.open_class_count}</strong>`);
  }
  if (res.promotion) {
    const p = res.promotion;
    if (p.promoted && p.promoted.length) {
      details.push("Đôn từ hàng chờ (MC2b): " + p.promoted.map((x) => `<code>${esc(x.student_id)}</code> (seq=${x.seq_no})`).join(", "));
    }
    if (p.evicted && p.evicted.length) {
      details.push("Auto-Evict (RB8): " + p.evicted.map((x) => `<code>${esc(x.student_id)}</code> [${esc(x.reason)}${x.conflict_class_id ? " · " + esc(x.conflict_class_id) : ""}]`).join(", "));
    }
    if (p.waitlist_empty) {
      details.push(`<code>WAITLIST_EMPTY</code>: Danh sách chờ đã cạn trước khi lấp hết chỗ trống.`);
    }
  }
  $("feedbackDetails").innerHTML = details.map((d) => `<div>${d}</div>`).join("");

  const sugWrap = $("feedbackSuggestions");
  if (res.suggestions && res.suggestions.length > 0) {
    sugWrap.innerHTML = `
      <div class="subhead">Gợi ý lớp thay thế khớp lịch trống tức thì <span class="req-tag">YCĐX2</span></div>
      ${renderSuggestionCards(res.suggestions, contextAction === "transfer" ? "transfer" : "register")}
    `;
  } else {
    sugWrap.innerHTML = "";
  }
}

function renderSuggestionCards(items, mode) {
  if (!items || !items.length) return `<div class="muted">Không có lớp thay thế phù hợp.</div>`;
  return `<div class="item-stack">${items.map((c) => `
    <div class="row-card">
      <div>
        <div class="cell-main"><span class="mono">${esc(c.class_id)}</span> · ${esc(c.course_name)}</div>
        <div class="cell-sub">${esc(c.schedule)} · Phòng ${esc(c.room)} · GV: ${esc(c.lecturer)} · Còn <strong>${c.available_slots}</strong> chỗ (${c.enrolled_count}/${c.max_capacity})</div>
      </div>
      <div class="row-card-actions">
        ${mode === "transfer"
          ? `<button class="btn btn-primary btn-sm" onclick="pickTransferTarget('${esc(c.class_id)}')">Chọn lớp này</button>`
          : `<button class="btn btn-primary btn-sm" onclick="doRegister('${esc(c.class_id)}')">Đăng ký ngay</button>`}
      </div>
    </div>
  `).join("")}</div>`;
}

// ---------------- Data Refresh ----------------

async function refreshAll(keepFilter = false) {
  const ov = await runCmd("overview", [], false);
  if (ov.status !== "OK") return;
  state.overview = ov;

  populateSelects();
  if (!state.activeStudentId && ov.students.length > 0) {
    // Default to 25162136 (Le Hoang Vinh) if present, else first student.
    const vinh = ov.students.find((s) => s.student_id === "25162136");
    state.activeStudentId = vinh ? vinh.student_id : ov.students[0].student_id;
  }
  $("activeStudentSelect").value = state.activeStudentId;

  await refreshStudentProfile();
  if (keepFilter && state.filterActive) {
    await applyFilter(false);
  } else {
    state.filterActive = false;
    state.displayedClasses = [...ov.classes].sort((a, b) =>
      b.available_slots !== a.available_slots
        ? b.available_slots - a.available_slots
        : a.class_id.localeCompare(b.class_id)
    );
    $("filterStatusLine").textContent = `Đang hiển thị toàn bộ ${state.displayedClasses.length} lớp trong kỳ (sắp theo chỗ trống giảm dần).`;
    renderClassTable();
  }
  renderAdminView();
}

function populateSelects() {
  const ov = state.overview;
  const studentOpts = ov.students
    .map((s) => `<option value="${esc(s.student_id)}">${esc(s.student_id)} — ${esc(s.full_name)} (${s.current_credits}/${s.max_credits} TC)</option>`)
    .join("");
  const curActive = $("activeStudentSelect").value || state.activeStudentId;
  $("activeStudentSelect").innerHTML = studentOpts;
  if (curActive) $("activeStudentSelect").value = curActive;

  const curSpStu = $("spStudent").value;
  $("spStudent").innerHTML = studentOpts;
  if (curSpStu) $("spStudent").value = curSpStu;

  const courseOpts = ov.courses
    .map((c) => `<option value="${esc(c.course_id)}">${esc(c.course_id)} — ${esc(c.course_name || "(Chưa có tên)")} (${c.credits} TC)</option>`)
    .join("");
  for (const id of ["suggestCourse", "opCourse"]) {
    const prev = $(id).value;
    $(id).innerHTML = courseOpts;
    if (prev) $(id).value = prev;
  }

  const classOpts = ov.classes
    .map((c) => `<option value="${esc(c.class_id)}">${esc(c.class_id)} (${c.enrolled_count}/${c.max_capacity}, chờ: ${c.waitlist_count})</option>`)
    .join("");
  for (const id of ["spClass", "capClass"]) {
    const prev = $(id).value;
    $(id).innerHTML = classOpts;
    if (prev) $(id).value = prev;
  }
}

async function refreshStudentProfile() {
  if (!state.activeStudentId) return;
  const res = await runCmd("student", [state.activeStudentId], false);
  if (res.status !== "FOUND") return;
  state.studentProfile = res.data;

  // Fetch exact dynamic ranks via C++ YCĐX3 (rank) for every waitlisted class.
  state.waitlistRanks = {};
  for (const w of res.data.waitlisted) {
    const rk = await runCmd("rank", [state.activeStudentId, w.class_id], false);
    if (rk.status === "RANK") {
      state.waitlistRanks[w.class_id] = `${rk.rank}/${rk.waitlist_total}`;
    }
  }
  renderStudentPanel();
}

// ---------------- Rendering ----------------

function renderStudentPanel() {
  const s = state.studentProfile;
  if (!s) return;
  $("stuName").textContent = s.full_name;
  $("stuMeta").textContent = `${s.student_id} · ${s.major_code} · ${s.cohort} · ${s.email}`;
  const isOver = s.current_credits > s.max_credits;
  $("stuCredits").textContent = `${s.current_credits} / ${s.max_credits} TC`;
  $("stuCredits").className = `credit-val mono ${isOver ? "over" : ""}`;
  const pct = Math.min(100, s.max_credits > 0 ? Math.round((s.current_credits / s.max_credits) * 100) : 0);
  $("creditBar").style.width = `${pct}%`;
  $("creditBar").className = `progress-fill ${isOver ? "over" : ""}`;

  // Enrolled list
  if (!s.enrolled.length) {
    $("enrolledList").innerHTML = `<div class="muted">Sinh viên chưa ghi danh lớp nào.</div>`;
  } else {
    $("enrolledList").innerHTML = s.enrolled.map((e) => `
      <div class="row-card">
        <div>
          <div class="cell-main">
            <span class="mono">${esc(e.class_id)}</span> · ${esc(e.course_name)}
            ${e.is_special ? `<span class="badge badge-warn">SPECIAL</span>` : ""}
          </div>
          <div class="cell-sub">${esc(e.schedule)} · ${e.credits} TC${e.is_special ? ` · Lý do: ${esc(e.special_reason)}` : ""}</div>
        </div>
        <div class="row-card-actions">
          <button class="btn btn-secondary btn-sm" onclick="openTransferModal('${esc(e.class_id)}', '${esc(e.course_id)}')">Chuyển lớp</button>
          <button class="btn btn-danger btn-sm" onclick="doDrop('${esc(e.class_id)}')">Hủy</button>
        </div>
      </div>
    `).join("");
  }

  // Waitlisted list
  if (!s.waitlisted.length) {
    $("waitlistList").innerHTML = `<div class="muted">Sinh viên không nằm trong danh sách chờ nào.</div>`;
  } else {
    $("waitlistList").innerHTML = s.waitlisted.map((w) => {
      const rankTxt = state.waitlistRanks[w.class_id] || "—";
      return `
        <div class="row-card">
          <div>
            <div class="cell-main">
              <span class="mono">${esc(w.class_id)}</span> · ${esc(w.course_name)}
              <span class="badge badge-info">Hạng ${esc(rankTxt)}</span>
            </div>
            <div class="cell-sub mono">seq_no=${w.seq_no} · ${esc(w.timestamp)}</div>
          </div>
          <div class="row-card-actions">
            <button class="btn btn-secondary btn-sm" onclick="doCheckRank('${esc(w.class_id)}')">Xem hạng</button>
            <button class="btn btn-danger btn-sm" onclick="doWithdraw('${esc(w.class_id)}')">Rút chờ</button>
          </div>
        </div>
      `;
    }).join("");
  }

  // Weekly Timetable Grid
  const days = [
    { d: 2, label: "Thứ 2" }, { d: 3, label: "Thứ 3" }, { d: 4, label: "Thứ 4" },
    { d: 5, label: "Thứ 5" }, { d: 6, label: "Thứ 6" }, { d: 7, label: "Thứ 7" },
    { d: 8, label: "CN" },
  ];
  $("timetableGrid").innerHTML = days.map(({ d, label }) => {
    const slots = s.enrolled
      .filter((e) => e.day === d)
      .sort((a, b) => a.start_minute - b.start_minute);
    const body = slots.length
      ? slots.map((e) => `
          <div class="tt-slot ${e.is_special ? "special" : ""}">
            <span class="mono"><strong>${esc(e.class_id)}</strong></span>
            <span class="muted"> · ${esc(e.schedule.split(" ").slice(1).join(" "))}</span>
          </div>
        `).join("")
      : `<span class="muted" style="font-size:12px;padding-top:3px">Trống</span>`;
    return `<div class="tt-col"><div class="tt-day">${label}</div><div class="tt-slots">${body}</div></div>`;
  }).join("");
}

function renderClassTable() {
  const tbody = $("classTableBody");
  if (!state.displayedClasses.length) {
    tbody.innerHTML = `<tr><td colspan="5" class="muted">Không có lớp học phần nào khớp điều kiện lọc.</td></tr>`;
    return;
  }
  tbody.innerHTML = state.displayedClasses.map((c) => `
    <tr>
      <td>
        <div class="cell-main mono">${esc(c.class_id)} ${c.is_added ? `<span class="badge badge-info">Mở thêm</span>` : ""}</div>
        <div class="cell-sub">${esc(c.course_id)} — ${esc(c.course_name)}</div>
      </td>
      <td>
        <div><strong>${c.credits} TC</strong></div>
        <div class="cell-sub">${esc(c.department_code)}</div>
      </td>
      <td>
        <div class="mono">${esc(c.schedule)}</div>
        <div class="cell-sub">Phòng ${esc(c.room)} · ${esc(c.lecturer)}</div>
      </td>
      <td class="num mono">
        <div>${c.enrolled_count}/${c.max_capacity}${c.special_count > 0 ? ` <span class="badge badge-warn">+${c.special_count} SP</span>` : ""}</div>
        <div class="cell-sub">Trống: <strong>${c.available_slots}</strong> · Chờ: ${c.waitlist_count}</div>
      </td>
      <td class="actions-col">
        <button class="btn btn-primary btn-sm" onclick="doRegister('${esc(c.class_id)}')">Đăng ký</button>
        <button class="btn btn-ghost btn-sm" onclick="quickSuggest('${esc(c.course_id)}', '${esc(c.class_id)}')" title="Gợi ý lớp thay thế (YCĐX2)">Thay thế</button>
      </td>
    </tr>
  `).join("");
}

function renderAdminView() {
  const ov = state.overview;
  if (!ov) return;
  $("kpiK").textContent = ov.config.k;
  $("kpiN").textContent = ov.config.n;
  $("kpiSeq").textContent = ov.config.next_seq_no;
  $("kpiTotals").textContent = `${ov.students.length} / ${ov.courses.length} / ${ov.classes.length}`;

  $("adminCoursesBody").innerHTML = ov.courses.map((c) => {
    const canOpen = c.total_waitlist > ov.config.k && c.added_class_count < ov.config.n;
    const hitLimit = c.added_class_count >= ov.config.n;
    const statusBadge = canOpen
      ? `<span class="badge badge-ok">Đủ điều kiện mở lớp</span>`
      : hitLimit
      ? `<span class="badge badge-err">Chạm trần n</span>`
      : `<span class="badge">Chưa vượt k</span>`;
    return `
      <tr>
        <td class="mono"><strong>${esc(c.course_id)}</strong></td>
        <td>${esc(c.course_name || "(Trống)")}</td>
        <td class="num mono">${c.open_class_count}</td>
        <td class="num mono">${c.added_class_count} / ${ov.config.n}</td>
        <td class="num mono"><strong>${c.total_waitlist}</strong> / &gt;${ov.config.k}</td>
        <td>${statusBadge}</td>
      </tr>
    `;
  }).join("");

  $("adminClassesBody").innerHTML = ov.classes.map((c) => `
    <tr>
      <td class="mono"><strong>${esc(c.class_id)}</strong> ${c.is_added ? `<span class="badge badge-info">Mở thêm</span>` : ""}</td>
      <td class="cell-sub mono">${esc(c.schedule)} · ${esc(c.room)}</td>
      <td class="num mono">${c.enrolled_count} / ${c.max_capacity}</td>
      <td class="num mono">${c.special_count}</td>
      <td class="num mono"><strong>${c.available_slots}</strong></td>
      <td class="num mono">${c.waitlist_count}</td>
    </tr>
  `).join("");
}

function renderLogs() {
  $("logCount").textContent = state.logs.length;
  if (!state.logs.length) {
    $("engineLogList").innerHTML = `<div class="muted">Chưa có lệnh nào được thực thi.</div>`;
    return;
  }
  $("engineLogList").innerHTML = state.logs.map((l) => `
    <div class="log-item">
      <div class="log-head">
        <div>
          <span class="badge ${badgeClass(l.status)}">${esc(l.status)}</span>
          <code style="margin-left:6px">${esc(l.cmd)}</code>
        </div>
        <div class="muted mono">${esc(l.time)} · ${l.ms} ms</div>
      </div>
      <details>
        <summary class="muted" style="cursor:pointer;margin-top:4px">Xem phản hồi JSON từ C++</summary>
        <pre class="log-pre">${esc(JSON.stringify(l.payload, null, 2))}</pre>
      </details>
    </div>
  `).join("");
}

// ---------------- Interactive Actions ----------------

async function applyFilter(logIt = true) {
  const mn = $("filterMinCr").value;
  const mx = $("filterMaxCr").value;
  const day = $("filterDay").value;
  const dept = $("filterDept").value.trim();
  const args = dept ? [mn, mx, day, dept] : [mn, mx, day];
  const res = await runCmd("filter", args, logIt);
  state.filterActive = true;
  if (res.status === "OK") {
    state.displayedClasses = res.items || [];
    $("filterStatusLine").textContent = `MC2(a) OK: tìm thấy ${state.displayedClasses.length} lớp (Thứ ${day}, tín chỉ [${mn}, ${mx}]${dept ? `, khoa ${dept.toUpperCase()}` : ""}).`;
  } else {
    state.displayedClasses = [];
    $("filterStatusLine").textContent = `[${res.status}] ${res.message}`;
    showFeedback(res, "filter");
  }
  renderClassTable();
}

async function doPrefixSearch() {
  const q = $("prefixInput").value;
  const k = $("prefixLimit").value || "10";
  if (!q.trim()) {
    $("prefixMeta").textContent = "";
    $("prefixResults").innerHTML = "";
    return;
  }
  const res = await runCmd("prefix", [q, k]);
  if (res.status === "OK") {
    $("prefixMeta").innerHTML = `Chuẩn hóa: <code>${esc(res.query_normalized)}</code> · Tổng khớp: <strong>${res.total_matches}</strong> · Hiển thị: <strong>${res.returned_count}</strong> · Còn lại: <strong>${res.remaining}</strong>`;
    $("prefixResults").innerHTML = res.items.map((x) => `
      <div class="prefix-item">
        <div>
          <span class="badge ${x.match_by === "ID" ? "badge-info" : "badge-ok"}">${esc(x.match_by)}</span>
          <strong class="mono" style="margin-left:6px">${esc(x.course_id)}</strong> — ${esc(x.course_name || "(Trống)")}
          <span class="muted">(${x.credits} TC · ${esc(x.department_code)} · ${x.open_class_count} lớp mở)</span>
        </div>
        <button class="btn btn-secondary btn-sm" onclick="quickSuggest('${esc(x.course_id)}', '')">Xem lớp mở (YCĐX2)</button>
      </div>
    `).join("");
  } else {
    $("prefixMeta").innerHTML = `<span class="badge ${badgeClass(res.status)}">${esc(res.status)}</span> ${esc(res.message)}`;
    $("prefixResults").innerHTML = "";
  }
}

async function doMc1Lookup() {
  const type = $("mc1Type").value;
  const key = $("mc1Key").value;
  const res = await runCmd(type, [key]);
  if (res.status === "FOUND" && type === "class") {
    const c = res.data;
    $("mc1Result").innerHTML = `<div class="lookup-box">
      <span class="badge badge-ok">FOUND</span> <strong class="mono">${esc(c.class_id)}</strong> — ${esc(c.course_name)} (${c.credits} TC, Khoa ${esc(c.department_code)})<br/>
      Lịch: <code class="mono">${esc(c.schedule)}</code> · Phòng ${esc(c.room)} · GV: ${esc(c.lecturer)} · Sĩ số: <strong>${c.enrolled_count}/${c.max_capacity}</strong> (SPECIAL: ${c.special_count}, Trống: ${c.available_slots}, Chờ: ${c.waitlist_count})
    </div>`;
  } else if (res.status === "FOUND" && type === "student") {
    const s = res.data;
    $("mc1Result").innerHTML = `<div class="lookup-box">
      <span class="badge badge-ok">FOUND</span> <strong class="mono">${esc(s.student_id)}</strong> — ${esc(s.full_name)} (${esc(s.major_code)}, ${esc(s.cohort)}) · Tín chỉ: <strong>${s.current_credits}/${s.max_credits}</strong><br/>
      ENROLLED: ${s.enrolled.map((e) => `<code>${esc(e.class_id)}</code>`).join(", ") || "Không"} · WAITLISTED: ${s.waitlisted.map((w) => `<code>${esc(w.class_id)}</code> (seq=${w.seq_no})`).join(", ") || "Không"}
    </div>`;
  } else {
    $("mc1Result").innerHTML = `<div class="lookup-box"><span class="badge ${badgeClass(res.status)}">${esc(res.status)}</span> ${esc(res.message)}</div>`;
  }
}

window.doRegister = async function (classId) {
  const res = await runCmd("register", [state.activeStudentId, classId]);
  showFeedback(res, "register");
  await refreshAll(state.filterActive);
};

window.doDrop = async function (classId) {
  const res = await runCmd("drop", [state.activeStudentId, classId]);
  showFeedback(res, "drop");
  await refreshAll(state.filterActive);
};

window.doCheckRank = async function (classId) {
  const res = await runCmd("rank", [state.activeStudentId, classId]);
  showFeedback(res, "rank");
  await refreshStudentProfile();
};

window.doWithdraw = async function (classId) {
  const res = await runCmd("withdraw", [state.activeStudentId, classId]);
  showFeedback(res, "withdraw");
  await refreshAll(state.filterActive);
};

window.quickSuggest = async function (courseId, excludeClassId) {
  $("suggestCourse").value = courseId;
  $("suggestExclude").value = excludeClassId || "";
  await runSuggest();
  $("suggestForm").scrollIntoView({ behavior: "smooth", block: "center" });
};

async function runSuggest() {
  const crs = $("suggestCourse").value;
  const ex = $("suggestExclude").value.trim();
  const args = ex ? [state.activeStudentId, crs, ex] : [state.activeStudentId, crs];
  const res = await runCmd("suggest", args);
  if (res.status === "OK") {
    $("suggestMeta").textContent = res.items.length
      ? `Tìm thấy ${res.items.length} lớp thay thế cùng môn ${crs} (sắp giảm dần theo số chỗ trống):`
      : res.message;
    $("suggestResults").innerHTML = renderSuggestionCards(res.items, "register");
  } else {
    $("suggestMeta").innerHTML = `<span class="badge ${badgeClass(res.status)}">${esc(res.status)}</span> ${esc(res.message)}`;
    $("suggestResults").innerHTML = "";
  }
}

// Transfer Modal (YCĐX1)
window.openTransferModal = async function (oldClassId, courseId) {
  state.transferCtx = { oldClassId, courseId };
  $("transferSubtitle").innerHTML = `Sinh viên <code>${esc(state.activeStudentId)}</code> chuyển từ lớp nguồn <code>${esc(oldClassId)}</code> (môn <code>${esc(courseId)}</code>):`;
  $("transferTargetInput").value = "";
  $("transferAltList").innerHTML = `<div class="muted">Đang gọi YCĐX2 tìm lớp thay thế khớp lịch trống...</div>`;
  $("transferModal").classList.remove("hidden");

  const sug = await runCmd("suggest", [state.activeStudentId, courseId, oldClassId]);
  $("transferAltList").innerHTML = sug.status === "OK"
    ? renderSuggestionCards(sug.items, "transfer")
    : `<div class="muted">${esc(sug.message)}</div>`;
};

window.pickTransferTarget = function (classId) {
  $("transferTargetInput").value = classId;
};

function closeTransferModal() {
  $("transferModal").classList.add("hidden");
  state.transferCtx = null;
}

async function confirmTransfer() {
  if (!state.transferCtx) return;
  const newId = $("transferTargetInput").value.trim();
  const res = await runCmd("transfer", [state.activeStudentId, state.transferCtx.oldClassId, newId]);
  closeTransferModal();
  showFeedback(res, "transfer");
  await refreshAll(state.filterActive);
}

// ---------------- Event Bindings ----------------

document.querySelectorAll(".tab-btn").forEach((btn) => {
  btn.addEventListener("click", () => {
    document.querySelectorAll(".tab-btn").forEach((b) => b.classList.remove("active"));
    document.querySelectorAll(".tab-panel").forEach((p) => p.classList.remove("active"));
    btn.classList.add("active");
    $(`tab-${btn.dataset.tab}`).classList.add("active");
  });
});

$("activeStudentSelect").addEventListener("change", async (e) => {
  state.activeStudentId = e.target.value;
  await refreshStudentProfile();
});

$("btnSave").addEventListener("click", async () => {
  const res = await runCmd("save", []);
  showFeedback(res, "save");
});

$("btnReload").addEventListener("click", async () => {
  const res = await runCmd("reload", []);
  showFeedback({ status: res.status, message: res.status === "OK" ? "Đã nạp lại toàn bộ 5 tệp CSV từ đĩa." : res.message });
  await refreshAll(false);
});

$("feedbackClose").addEventListener("click", () => $("feedbackBanner").classList.add("hidden"));

let prefixTimer = null;
$("prefixInput").addEventListener("input", () => {
  clearTimeout(prefixTimer);
  prefixTimer = setTimeout(doPrefixSearch, 180);
});
$("btnPrefixSearch").addEventListener("click", doPrefixSearch);
$("btnMc1Lookup").addEventListener("click", doMc1Lookup);

$("filterForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  await applyFilter(true);
});

$("btnShowAllClasses").addEventListener("click", () => refreshAll(false));

$("suggestForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  await runSuggest();
});

$("closeTransferModal").addEventListener("click", closeTransferModal);
$("cancelTransferBtn").addEventListener("click", closeTransferModal);
$("confirmTransferBtn").addEventListener("click", confirmTransfer);

$("specialForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const res = await runCmd("special", [$("spStudent").value, $("spClass").value, $("spReason").value]);
  showFeedback(res, "special");
  if (res.status === "ENROLLED_SPECIAL") $("spReason").value = "";
  await refreshAll(state.filterActive);
});

$("capacityForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const res = await runCmd("capacity", [$("capClass").value, $("capNew").value]);
  showFeedback(res, "capacity");
  await refreshAll(state.filterActive);
});

$("openClassForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const res = await runCmd("open", [
    $("opCourse").value,
    $("opClassId").value,
    $("opLecturer").value,
    $("opDay").value,
    $("opStart").value,
    $("opEnd").value,
    $("opRoom").value,
    $("opCap").value,
  ]);
  showFeedback(res, "open");
  if (res.status === "CLASS_CREATED") $("opClassId").value = "";
  await refreshAll(state.filterActive);
});

$("btnClearLogs").addEventListener("click", () => {
  state.logs = [];
  renderLogs();
});

// Initial bootstrap
refreshAll(false);
