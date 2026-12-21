// Top-Nav Course Registration & Academic Affairs Portal backed by C++17 DSA Core via /api/cmd.

const state = {
  role: null,
  activeStudentId: "",
  adminName: "Phòng Đào tạo",
  selectedAdminStudentId: "",
  overview: null,
  studentProfile: null,
  waitlistRanks: {},
  displayedClasses: [],
  filterActive: false,
  selectedDay: 0,
  logs: [],
  transferCtx: null,
  lastModalOpener: null,
};

const $ = (id) => document.getElementById(id);

const STATUS_LABELS = {
  OK: "Thành công",
  FOUND: "Đã tìm thấy",
  ENROLLED: "Đã đăng ký",
  WAITLISTED: "Đã vào hàng chờ",
  DROPPED: "Đã hủy lớp",
  TRANSFERRED: "Đã chuyển lớp",
  ENROLLED_SPECIAL: "Đã ghi danh đặc cách",
  CAPACITY_UPDATED: "Đã cập nhật sĩ số",
  CLASS_CREATED: "Đã mở lớp mới",
  RANK: "Thứ hạng hàng chờ",
  LEFT_WAITLIST: "Đã rút hàng chờ",
  TIME_CONFLICT: "Trùng lịch học",
  CREDIT_LIMIT_EXCEEDED: "Vượt hạn mức tín chỉ",
  ALREADY_ENROLLED: "Đã đăng ký môn này",
  ALREADY_WAITLISTED: "Đang trong hàng chờ",
  CLASS_FULL: "Lớp đã đầy",
  NOT_FOUND: "Không tìm thấy",
  NO_MATCH: "Không có kết quả",
  INVALID_PARAMETER: "Tham số không hợp lệ",
  INVALID_CAPACITY: "Sĩ số không hợp lệ",
  WAITLIST_BELOW_THRESHOLD: "Chưa đủ ngưỡng mở lớp",
  MAX_OPEN_CLASS_REACHED: "Đã đạt giới hạn mở lớp",
  DUPLICATE_CLASS_ID: "Trùng mã lớp",
  REASON_REQUIRED: "Thiếu lý do đặc cách",
};

function esc(s) {
  return String(s ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function initialsOf(name) {
  const parts = String(name || "").trim().split(/\s+/).filter(Boolean);
  if (!parts.length) return "SV";
  if (parts.length === 1) return parts[0].slice(0, 2).toUpperCase();
  return (parts[0][0] + parts[parts.length - 1][0]).toUpperCase();
}

function timeToMinutes(hhmm) {
  const [h, m] = String(hhmm || "07:00").split(":").map(Number);
  return (Number.isFinite(h) ? h : 7) * 60 + (Number.isFinite(m) ? m : 0);
}

function statusTone(status) {
  if (["OK", "FOUND", "ENROLLED", "DROPPED", "TRANSFERRED", "ENROLLED_SPECIAL",
       "CAPACITY_UPDATED", "CLASS_CREATED", "RANK", "LEFT_WAITLIST"].includes(status)) {
    return "ok";
  }
  if (["WAITLISTED", "NO_MATCH"].includes(status)) return "warn";
  return "err";
}

function pillClass(status) {
  const t = statusTone(status);
  return t === "ok" ? "pill-pos" : t === "warn" ? "pill-warn" : "pill-neg";
}

function statusLabel(status) {
  return STATUS_LABELS[status] || status;
}

async function runCmd(action, args = [], recordLog = true) {
  const res = await fetch("/api/cmd", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ action, args }),
  });
  const data = await res.json();
  if (typeof data._elapsed_ms === "number" && $("engineLastMs")) {
    $("engineLastMs").textContent = `C++17 · ${data._elapsed_ms.toFixed(2)} ms`;
  }
  if (recordLog) {
    state.logs.unshift({
      time: new Date().toLocaleTimeString("vi-VN"),
      cmd: data._cmd || `${action} ${args.join(" ")}`.trim(),
      ms: data._elapsed_ms ?? 0,
      status: data.status || "OK",
      payload: data,
    });
    if (state.logs.length > 100) state.logs.pop();
    renderLogs();
  }
  return data;
}

// =========================================================================
// 1. LOGIN & NAVIGATION
// =========================================================================

async function initLoginGateway() {
  const ov = await runCmd("overview", [], false);
  if (ov.status !== "OK") return;
  state.overview = ov;

  $("loginStatStudents").textContent = ov.students.length;
  $("loginStatCourses").textContent = ov.courses.length;
  $("loginStatClasses").textContent = ov.classes.length;

  $("quickStudentChips").innerHTML = ov.students.slice(0, 6).map((s) => `
    <button type="button" class="stu-chip" onclick="quickStudentLogin('${esc(s.student_id)}')">
      <span class="chip-av">${esc(initialsOf(s.full_name))}</span>
      <span class="chip-text">
        <span class="stu-chip-name">${esc(s.full_name)}</span>
        <span class="stu-chip-id">${esc(s.student_id)}</span>
      </span>
    </button>
  `).join("");
}

window.quickStudentLogin = function (sid) {
  $("loginStudentId").value = sid;
  loginAsStudent(sid);
};

async function loginAsStudent(rawId) {
  const errEl = $("loginError");
  errEl.classList.add("hidden");
  const res = await runCmd("student", [rawId], true);
  if (res.status !== "FOUND") {
    errEl.textContent = res.message || "Không tìm thấy mã số sinh viên";
    errEl.classList.remove("hidden");
    return;
  }

  state.role = "student";
  state.activeStudentId = res.data.student_id;
  state.selectedDay = 0;
  state.filterActive = false;

  document.querySelectorAll(".day-chip").forEach((c) => c.classList.toggle("active", c.dataset.day === "0"));
  $("prefixInput").value = "";
  $("prefixDrawer").classList.add("hidden");
  $("prefixResults").innerHTML = "";
  $("suggestMeta").textContent = "";
  $("suggestResults").innerHTML = "";
  $("stuLookupResult").innerHTML = "";

  $("loginScreen").classList.add("hidden");
  $("appShell").classList.remove("hidden", "role-admin");
  $("navStudent").classList.remove("hidden");
  $("navAdmin").classList.add("hidden");
  $("tbStudentChip").classList.remove("hidden");
  $("tbAdminTools").classList.add("hidden");
  $("feedbackBanner").classList.add("hidden");

  switchView("stu-catalog");
  await refreshAll(false);
}

async function loginAsAdmin(name) {
  state.role = "admin";
  state.adminName = name.trim() || "Phòng Đào tạo";

  $("loginScreen").classList.add("hidden");
  $("appShell").classList.remove("hidden");
  $("appShell").classList.add("role-admin");
  $("tbAdminName").textContent = state.adminName;
  $("navStudent").classList.add("hidden");
  $("navAdmin").classList.remove("hidden");
  $("tbStudentChip").classList.add("hidden");
  $("tbAdminTools").classList.remove("hidden");
  $("feedbackBanner").classList.add("hidden");

  switchView("adm-overview");
  await refreshAll(false);
}

function logoutToGateway() {
  state.role = null;
  state.activeStudentId = "";
  state.studentProfile = null;
  $("appShell").classList.add("hidden");
  $("loginScreen").classList.remove("hidden");
  $("feedbackBanner").classList.add("hidden");
  initLoginGateway();
}

function switchView(viewId) {
  document.querySelectorAll(".tb-link").forEach((b) => {
    b.classList.toggle("active", b.dataset.view === viewId);
  });
  document.querySelectorAll(".view").forEach((v) => {
    v.classList.toggle("active", v.id === `view-${viewId}`);
  });
}

function switchInspectorTab(tabKey) {
  document.querySelectorAll(".insp-tab").forEach((b) => {
    b.classList.toggle("active", b.dataset.insp === tabKey);
  });
  $("capacityForm").classList.toggle("hidden", tabKey !== "cap");
  $("openClassForm").classList.toggle("hidden", tabKey !== "open");
}

// =========================================================================
// 2. FEEDBACK BANNER & SUGGESTION CARDS
// =========================================================================

function showFeedback(res, contextAction = "") {
  const banner = $("feedbackBanner");
  banner.className = `feedback tone-${statusTone(res.status)}`;
  $("feedbackStatus").className = `pill ${pillClass(res.status)}`;
  $("feedbackStatus").textContent = statusLabel(res.status);
  $("feedbackMessage").textContent = res.message || contextAction;

  const details = [];
  if (res.seq_no > 0 && res.status === "WAITLISTED") {
    details.push(`Thứ hạng hiện tại: <strong>${res.rank}/${res.waitlist_total}</strong>`);
  }
  if (res.removed_waitlist_class_id) {
    details.push(`Đã gỡ mục chờ tại lớp <code>${esc(res.removed_waitlist_class_id)}</code>`);
  }
  if (res.status === "CLASS_CREATED") {
    details.push(`Số lớp mở mới của học phần: <strong>${res.open_class_count}</strong>`);
  }
  if (res.promotion) {
    const p = res.promotion;
    if (p.promoted?.length) {
      details.push("Đôn hàng chờ: " + p.promoted.map((x) => `<code>${esc(x.student_id)}</code>`).join(", "));
    }
    if (p.evicted?.length) {
      details.push("Tự động loại khỏi chờ: " + p.evicted.map((x) => `<code>${esc(x.student_id)}</code> (${esc(statusLabel(x.reason))})`).join(", "));
    }
  }
  $("feedbackDetails").innerHTML = details.map((d) => `<div>${d}</div>`).join("");

  const sugWrap = $("feedbackSuggestions");
  if (state.role === "student" && res.suggestions && res.suggestions.length > 0) {
    sugWrap.innerHTML = `
      <div class="sub-label">Lớp thay thế khớp lịch trống</div>
      ${renderSuggestionCards(res.suggestions, contextAction === "transfer" ? "transfer" : "register")}
    `;
  } else {
    sugWrap.innerHTML = "";
  }
  banner.scrollIntoView({ behavior: "smooth", block: "nearest" });
}

function renderSuggestionCards(items, mode) {
  if (!items || !items.length) {
    return `<div class="empty-state">Không có lớp thay thế còn chỗ và khớp lịch trống</div>`;
  }
  return `<div class="stack-list">${items.map((c) => `
    <div class="item-row">
      <div>
        <div class="cell-title">${esc(c.course_name)} <span class="cc-code">${esc(c.class_id)}</span></div>
        <div class="cell-sub">${esc(c.schedule)} · ${esc(c.room)} · ${esc(c.lecturer)} · Còn <strong>${c.available_slots}</strong> chỗ</div>
      </div>
      <div class="row-actions">
        ${mode === "transfer"
          ? `<button type="button" class="btn btn-primary btn-xs" onclick="pickTransferTarget('${esc(c.class_id)}')">Chọn</button>`
          : `<button type="button" class="btn btn-primary btn-xs" onclick="doRegister('${esc(c.class_id)}')">Đăng ký</button>`}
      </div>
    </div>
  `).join("")}</div>`;
}

// =========================================================================
// 3. DATA REFRESH
// =========================================================================

async function refreshAll(keepFilter = false) {
  const ov = await runCmd("overview", [], false);
  if (ov.status !== "OK") return;
  state.overview = ov;

  populateSelects();

  if (state.role === "student") {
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
      $("filterStatusLine").textContent = `${state.displayedClasses.length} lớp học phần đang mở`;
      renderStudentClassList();
    }
  } else if (state.role === "admin") {
    if (!state.selectedAdminStudentId && ov.students.length > 0) {
      state.selectedAdminStudentId = ov.students[0].student_id;
    }
    renderAdminOverview();
    renderAdminRoster();
    await loadAdminStudentDetail(state.selectedAdminStudentId);
    renderAdminClassesTable();
  }
}

function populateSelects() {
  const ov = state.overview;
  const courseOpts = ov.courses
    .map((c) => `<option value="${esc(c.course_id)}">${esc(c.course_id)} — ${esc(c.course_name || "(Trống)")} (${c.credits} TC)</option>`)
    .join("");
  for (const id of ["suggestCourse", "opCourse"]) {
    const el = $(id);
    if (!el) continue;
    const prev = el.value;
    el.innerHTML = courseOpts;
    if (prev) el.value = prev;
  }

  const stuOpts = ov.students
    .map((s) => `<option value="${esc(s.student_id)}">${esc(s.student_id)} — ${esc(s.full_name)}</option>`)
    .join("");
  const spStu = $("spStudent");
  if (spStu) {
    const prev = spStu.value || state.selectedAdminStudentId;
    spStu.innerHTML = stuOpts;
    if (prev) spStu.value = prev;
  }

  const clsOpts = ov.classes
    .map((c) => `<option value="${esc(c.class_id)}">${esc(c.class_id)} (${c.enrolled_count}/${c.max_capacity})</option>`)
    .join("");
  let hadPrevCap = false;
  for (const id of ["spClass", "capClass"]) {
    const el = $(id);
    if (!el) continue;
    const prev = el.value;
    if (id === "capClass") hadPrevCap = Boolean(prev);
    el.innerHTML = clsOpts;
    if (prev) el.value = prev;
  }
  updateCapPreview(!hadPrevCap);
}

function updateCapPreview(syncInput = false) {
  const box = $("capClassPreview");
  const sel = $("capClass");
  if (!box || !sel || !state.overview) return;
  const c = state.overview.classes.find((x) => x.class_id === sel.value);
  if (!c) {
    box.innerHTML = `<span class="cell-sub">Chọn lớp học phần</span>`;
    return;
  }
  if (syncInput && $("capNew")) {
    $("capNew").value = c.max_capacity;
  }
  box.innerHTML = `
    <div class="cell-title">${esc(c.course_name)}</div>
    <div class="cell-sub"><span class="mono">${esc(c.class_id)}</span> · ${esc(c.schedule)} · ${esc(c.room)}</div>
    <div class="cell-sub" style="margin-top:4px">
      Sĩ số <strong>${c.enrolled_count}/${c.max_capacity}</strong> · Trống <strong>${c.available_slots}</strong> · Chờ <strong>${c.waitlist_count}</strong> · Đặc cách <strong>${c.special_count}</strong>
    </div>
  `;
}

// =========================================================================
// 4. STUDENT PORTAL (LIVE CART + MODERN CLASS CARDS + TIMETABLE)
// =========================================================================

async function refreshStudentProfile() {
  if (!state.activeStudentId) return;
  const res = await runCmd("student", [state.activeStudentId], false);
  if (res.status !== "FOUND") return;
  state.studentProfile = res.data;

  state.waitlistRanks = {};
  for (const w of res.data.waitlisted) {
    const rk = await runCmd("rank", [state.activeStudentId, w.class_id], false);
    if (rk.status === "RANK") {
      state.waitlistRanks[w.class_id] = `${rk.rank}/${rk.waitlist_total}`;
    }
  }
  renderStudentChromeAndCart();
}

function renderStudentChromeAndCart() {
  const s = state.studentProfile;
  if (!s) return;

  const isOver = s.current_credits > s.max_credits;
  const pct = Math.min(100, s.max_credits > 0 ? Math.round((s.current_credits / s.max_credits) * 100) : 0);

  // Topbar user chip
  $("tbAvatar").textContent = initialsOf(s.full_name);
  $("tbAccName").textContent = s.full_name;
  $("tbAccSub").textContent = `${s.student_id} · ${s.major_code}`;
  $("tbCreditsPill").textContent = `${s.current_credits}/${s.max_credits} TC`;
  $("tbCreditsPill").className = `credit-pill mono ${isOver ? "over" : ""}`;

  const wb = $("tbWaitCount");
  if (s.waitlisted.length > 0) {
    wb.textContent = s.waitlisted.length;
    wb.classList.remove("hidden");
  } else {
    wb.classList.add("hidden");
  }

  // Live Right Cart ("Học phần của tôi")
  $("cartStudentSub").textContent = `${s.student_id} · ${s.major_code} ${s.cohort}`;
  $("cartCreditVal").textContent = s.current_credits;
  $("cartCreditVal").className = `mono ${isOver ? "over" : ""}`;
  $("cartCreditMax").textContent = `/${s.max_credits} TC`;
  $("cartCreditBar").style.width = `${pct}%`;
  $("cartCreditBar").className = `meter-fill ${isOver ? "over" : ""}`;
  $("cartEnrolledCount").textContent = s.enrolled.length;
  $("cartWaitCount").textContent = s.waitlisted.length;

  $("cartEnrolledList").innerHTML = s.enrolled.length
    ? s.enrolled.map((e) => `
        <div class="cart-item">
          <div class="ci-top">
            <span class="ci-name">${esc(e.course_name)}</span>
            <span class="pill mono">${e.credits} TC</span>
          </div>
          <div class="ci-sub"><span class="mono">${esc(e.class_id)}</span> · ${esc(e.schedule)}${e.is_special ? " · Đặc cách" : ""}</div>
          <div class="ci-actions">
            <button type="button" class="btn btn-secondary btn-xs" onclick="openTransferModal('${esc(e.class_id)}', '${esc(e.course_id)}', this)">Chuyển lớp</button>
            <button type="button" class="btn btn-danger btn-xs" onclick="doDrop('${esc(e.class_id)}')">Hủy</button>
          </div>
        </div>
      `).join("")
    : `<div class="cart-empty">Chưa đăng ký lớp nào</div>`;

  $("cartWaitList").innerHTML = s.waitlisted.length
    ? s.waitlisted.map((w) => {
        const rk = state.waitlistRanks[w.class_id] || "—";
        return `
          <div class="cart-item">
            <div class="ci-top">
              <span class="ci-name">${esc(w.course_name)}</span>
              <span class="pill pill-accent mono">#${esc(rk)}</span>
            </div>
            <div class="ci-sub mono">${esc(w.class_id)}</div>
            <div class="ci-actions">
              <button type="button" class="btn btn-secondary btn-xs" onclick="doCheckRank('${esc(w.class_id)}')">Thứ hạng</button>
              <button type="button" class="btn btn-danger btn-xs" onclick="doWithdraw('${esc(w.class_id)}')">Rút chờ</button>
            </div>
          </div>
        `;
      }).join("")
    : `<div class="cart-empty">Không có lớp đang chờ</div>`;

  // Schedule tab full lists
  $("enrolledList").innerHTML = s.enrolled.length
    ? s.enrolled.map((e) => `
        <div class="item-row">
          <div>
            <div class="cell-title">${esc(e.course_name)} <span class="cc-code">${esc(e.class_id)}</span> ${e.is_special ? `<span class="pill pill-warn">Đặc cách</span>` : ""}</div>
            <div class="cell-sub">${esc(e.schedule)} · ${e.credits} TC</div>
          </div>
          <div class="row-actions">
            <button type="button" class="btn btn-secondary btn-xs" onclick="openTransferModal('${esc(e.class_id)}', '${esc(e.course_id)}', this)">Chuyển lớp</button>
            <button type="button" class="btn btn-danger btn-xs" onclick="doDrop('${esc(e.class_id)}')">Hủy</button>
          </div>
        </div>
      `).join("")
    : `<div class="empty-state">Chưa đăng ký lớp học phần nào</div>`;

  $("waitlistList").innerHTML = s.waitlisted.length
    ? s.waitlisted.map((w) => {
        const rk = state.waitlistRanks[w.class_id] || "—";
        return `
          <div class="item-row">
            <div>
              <div class="cell-title">${esc(w.course_name)} <span class="cc-code">${esc(w.class_id)}</span> <span class="pill pill-accent mono">#${esc(rk)}</span></div>
            </div>
            <div class="row-actions">
              <button type="button" class="btn btn-secondary btn-xs" onclick="doCheckRank('${esc(w.class_id)}')">Thứ hạng</button>
              <button type="button" class="btn btn-danger btn-xs" onclick="doWithdraw('${esc(w.class_id)}')">Rút chờ</button>
            </div>
          </div>
        `;
      }).join("")
    : `<div class="empty-state">Không có lớp đang chờ</div>`;

  renderTimetable(s.enrolled);
}

function renderTimetable(enrolled) {
  const days = [
    { d: 2, label: "Thứ 2" }, { d: 3, label: "Thứ 3" }, { d: 4, label: "Thứ 4" },
    { d: 5, label: "Thứ 5" }, { d: 6, label: "Thứ 6" }, { d: 7, label: "Thứ 7" },
    { d: 8, label: "CN" },
  ];
  const START = 420, END = 1080, PX = 44 / 60;

  let html = `<div class="tt-head-cell">Giờ</div>`;
  for (const { label } of days) html += `<div class="tt-head-cell">${label}</div>`;

  html += `<div class="tt-axis">`;
  for (let h = 7; h <= 17; ++h) {
    const topPos = h === 7 ? 10 : (h - 7) * 44;
    html += `<div class="tt-hr" style="top:${topPos}px">${String(h).padStart(2, "0")}:00</div>`;
  }
  html += `</div>`;

  const courseColors = {};
  let colorIdx = 0;
  for (const e of enrolled) {
    if (!(e.course_id in courseColors)) courseColors[e.course_id] = colorIdx++ % 4;
  }

  for (const { d } of days) {
    html += `<div class="tt-lane">`;
    for (const e of enrolled.filter((x) => x.day === d)) {
      const sMin = Math.max(START, Math.min(END - 30, e.start_minute));
      const eMin = Math.max(sMin + 30, Math.min(END, e.end_minute));
      const top = Math.round((sMin - START) * PX);
      const height = Math.max(44, Math.round((eMin - sMin) * PX) - 2);
      const clsTone = e.is_special ? "special" : `c-${courseColors[e.course_id]}`;
      const timeStr = e.schedule.split(" ").slice(1).join(" ");
      html += `
        <button type="button" class="tt-event ${clsTone}" style="top:${top}px;height:${height}px"
             title="${esc(e.course_name)} (${esc(e.class_id)} · ${esc(e.schedule)})"
             onclick="openTransferModal('${esc(e.class_id)}', '${esc(e.course_id)}', this)">
          <span class="tt-name">${esc(e.course_name)}</span>
          <span class="tt-id">${esc(e.class_id)}</span>
          ${height >= 64 ? `<span class="tt-time">${esc(timeStr)}</span>` : ""}
        </button>`;
    }
    html += `</div>`;
  }
  $("timetableBoard").innerHTML = html;
}

function renderStudentClassList() {
  const wrap = $("stuClassList");
  if (!state.displayedClasses.length) {
    wrap.innerHTML = `<div class="surface-card pad-card"><div class="empty-state">Không có lớp học phần phù hợp</div></div>`;
    return;
  }
  const enrolledList = state.studentProfile?.enrolled || [];
  const waitlistedList = state.studentProfile?.waitlisted || [];

  wrap.innerHTML = state.displayedClasses.map((c) => {
    const ratio = c.max_capacity > 0 ? Math.min(100, Math.round((c.enrolled_count / c.max_capacity) * 100)) : 100;
    const barTone = c.enrolled_count > c.max_capacity ? "over" : c.available_slots === 0 ? "full" : "";
    const freeTxt = c.available_slots > 0
      ? `<span class="seat-free">Còn ${c.available_slots} chỗ</span>`
      : `<span class="seat-full">Chờ ${c.waitlist_count}</span>`;

    const isEnrolledHere = enrolledList.some((e) => e.class_id === c.class_id);
    const sameCourseEn = enrolledList.find((e) => e.course_id === c.course_id && e.class_id !== c.class_id);
    const isWaitHere = waitlistedList.some((w) => w.class_id === c.class_id);
    const conflict = !isEnrolledHere
      ? enrolledList.find((e) =>
          (!sameCourseEn || e.class_id !== sameCourseEn.class_id) &&
          e.day === c.day && e.start_minute < c.end_minute && c.start_minute < e.end_minute
        )
      : null;

    let badge = "";
    let cardMod = "";
    let mainBtn = `<button type="button" class="btn btn-primary btn-sm" onclick="doRegister('${esc(c.class_id)}')">${c.available_slots > 0 ? "Đăng ký" : "Vào chờ"}</button>`;
    if (isEnrolledHere) {
      badge = `<span class="pill pill-pos">Đang học</span>`;
      cardMod = "is-enrolled";
      mainBtn = `<button type="button" class="btn btn-danger btn-sm" onclick="doDrop('${esc(c.class_id)}')">Hủy</button>`;
    } else if (isWaitHere) {
      const rk = state.waitlistRanks[c.class_id] || "";
      badge = `<span class="pill pill-accent mono">Chờ${rk ? " #" + esc(rk) : ""}</span>`;
      mainBtn = `<button type="button" class="btn btn-danger btn-sm" onclick="doWithdraw('${esc(c.class_id)}')">Rút chờ</button>`;
    } else if (sameCourseEn) {
      badge = `<span class="pill pill-accent">Cùng môn</span>`;
      mainBtn = `<button type="button" class="btn btn-secondary btn-sm" onclick="directTransfer('${esc(sameCourseEn.class_id)}', '${esc(c.class_id)}')">Chuyển lớp</button>`;
    } else if (conflict) {
      badge = `<span class="pill pill-neg">Trùng giờ</span>`;
      cardMod = "is-conflict";
    }

    return `
      <article class="class-card ${cardMod}">
        <div class="cc-info">
          <div class="cc-top">
            <span class="cc-course">${esc(c.course_name)}</span>
            ${c.is_added ? `<span class="pill pill-accent">Mở thêm</span>` : ""}
            ${badge}
          </div>
          <div class="cc-meta">
            <span class="cc-code">${esc(c.class_id)}</span>
            <span class="cc-sched">${esc(c.schedule)}</span>
            <span>${c.credits} TC · ${esc(c.department_code)}</span>
            <span>${esc(c.room)} · ${esc(c.lecturer)}</span>
          </div>
        </div>

        <div class="cc-seat">
          <div class="seat-top"><span class="mono">${c.enrolled_count}/${c.max_capacity}</span>${freeTxt}</div>
          <div class="seat-bar"><div class="seat-bar-fill ${barTone}" style="width:${ratio}%"></div></div>
        </div>

        <div class="cc-actions">
          ${mainBtn}
          <button type="button" class="btn btn-ghost btn-sm" onclick="openAltModal('${esc(c.course_id)}', '${esc(c.class_id)}', this)">Thay thế</button>
        </div>
      </article>
    `;
  }).join("");
}

async function applyFilter(logIt = true) {
  const mn = Number($("filterMinCr").value);
  const mx = Number($("filterMaxCr").value);
  const dept = $("filterDept").value.trim().toUpperCase();

  if (state.selectedDay === 0) {
    if (!Number.isFinite(mn) || !Number.isFinite(mx) || mn < 0 || mx < 0 || mn > mx) {
      state.displayedClasses = [];
      $("filterStatusLine").textContent = "Khoảng tín chỉ không hợp lệ";
      showFeedback({ status: "INVALID_PARAMETER", message: "Khoảng tín chỉ phải là số không âm và từ nhỏ đến lớn" }, "Lọc lớp học phần");
      renderStudentClassList();
      return;
    }
    const all = state.overview?.classes || [];
    const filtered = all
      .filter((c) => c.credits >= mn && c.credits <= mx && (!dept || (c.department_code || "").toUpperCase() === dept))
      .sort((a, b) =>
        b.available_slots !== a.available_slots
          ? b.available_slots - a.available_slots
          : a.class_id.localeCompare(b.class_id)
      );
    state.filterActive = Boolean(dept || mn !== 2 || mx !== 4);
    state.displayedClasses = filtered;
    $("filterStatusLine").textContent = state.filterActive
      ? `${filtered.length} lớp · Tất cả các thứ · ${mn}–${mx} TC${dept ? ` · ${dept}` : ""}`
      : `${filtered.length} lớp học phần đang mở`;
    renderStudentClassList();
    return;
  }

  const day = String(state.selectedDay);
  const args = dept ? [String(mn), String(mx), day, dept] : [String(mn), String(mx), day];
  const res = await runCmd("filter", args, logIt);
  state.filterActive = true;
  if (res.status === "OK") {
    state.displayedClasses = res.items || [];
    const dayTxt = state.selectedDay === 8 ? "CN" : `Thứ ${state.selectedDay}`;
    $("filterStatusLine").textContent = `${state.displayedClasses.length} lớp · ${dayTxt} · ${mn}–${mx} TC${dept ? ` · ${dept}` : ""}`;
  } else {
    state.displayedClasses = [];
    $("filterStatusLine").textContent = res.message || "Không tìm thấy lớp";
    showFeedback(res, "Lọc lớp học phần");
  }
  renderStudentClassList();
}

async function doPrefixSearch() {
  const q = $("prefixInput").value;
  if (!q.trim()) {
    $("prefixDrawer").classList.add("hidden");
    $("prefixResults").innerHTML = "";
    return;
  }
  const res = await runCmd("prefix", [q, "10"]);
  $("prefixDrawer").classList.remove("hidden");
  if (res.status === "OK") {
    $("prefixMeta").textContent = `${res.total_matches} học phần phù hợp`;
    $("prefixResults").innerHTML = res.items.map((x) => `
      <div class="prefix-card">
        <div>
          <div class="cell-title">${esc(x.course_name || "(Trống)")}</div>
          <div class="cell-sub"><span class="mono">${esc(x.course_id)}</span> · ${x.credits} TC · ${esc(x.department_code)} · ${x.open_class_count} lớp</div>
        </div>
        <button type="button" class="btn btn-secondary btn-xs" onclick="openAltModal('${esc(x.course_id)}', '', this)">Xem lớp</button>
      </div>
    `).join("");
  } else {
    $("prefixMeta").textContent = res.message || "Không tìm thấy học phần";
    $("prefixResults").innerHTML = "";
  }
}

window.doRegister = async function (classId) {
  closeAlt();
  const res = await runCmd("register", [state.activeStudentId, classId]);
  showFeedback(res, "Đăng ký lớp học phần");
  await refreshAll(state.filterActive);
};

window.doDrop = async function (classId) {
  const res = await runCmd("drop", [state.activeStudentId, classId]);
  showFeedback(res, "Hủy lớp học phần");
  await refreshAll(state.filterActive);
};

window.directTransfer = async function (oldId, newId) {
  const res = await runCmd("transfer", [state.activeStudentId, oldId, newId]);
  showFeedback(res, "Chuyển lớp học phần");
  await refreshAll(state.filterActive);
};

window.doCheckRank = async function (classId) {
  const res = await runCmd("rank", [state.activeStudentId, classId]);
  showFeedback(res, "Kiểm tra thứ hạng chờ");
  await refreshStudentProfile();
};

window.doWithdraw = async function (classId) {
  const res = await runCmd("withdraw", [state.activeStudentId, classId]);
  showFeedback(res, "Rút khỏi danh sách chờ");
  await refreshAll(state.filterActive);
};

window.openAltModal = async function (courseId, excludeId, openerEl = null) {
  state.lastModalOpener = openerEl || document.activeElement;
  $("altSubtitle").textContent = excludeId ? `${courseId} · Loại trừ ${excludeId}` : courseId;
  $("altModalBody").innerHTML = `<div class="empty-state">Đang tải danh sách...</div>`;
  $("altModal").classList.remove("hidden");
  $("closeAltModal").focus();
  const args = excludeId ? [state.activeStudentId, courseId, excludeId] : [state.activeStudentId, courseId];
  const res = await runCmd("suggest", args);
  $("altModalBody").innerHTML = res.status === "OK"
    ? renderSuggestionCards(res.items, "register")
    : `<div class="empty-state">${esc(res.message)}</div>`;
};

window.openTransferModal = async function (oldClassId, courseId, openerEl = null) {
  state.lastModalOpener = openerEl || document.activeElement;
  state.transferCtx = { oldClassId, courseId };
  $("transferSubtitle").textContent = `${oldClassId} · ${courseId}`;
  $("transferTargetInput").value = "";
  $("transferAltList").innerHTML = `<div class="empty-state">Đang tìm lớp phù hợp...</div>`;
  $("transferModal").classList.remove("hidden");
  $("transferTargetInput").focus();
  const sug = await runCmd("suggest", [state.activeStudentId, courseId, oldClassId]);
  $("transferAltList").innerHTML = sug.status === "OK"
    ? renderSuggestionCards(sug.items, "transfer")
    : `<div class="empty-state">${esc(sug.message)}</div>`;
};

window.pickTransferTarget = (cid) => {
  $("transferTargetInput").value = cid;
  $("confirmTransferBtn").focus();
};

// =========================================================================
// 5. ADMIN PORTAL
// =========================================================================

function renderAdminOverview() {
  const ov = state.overview;
  if (!ov) return;
  const totalWait = ov.courses.reduce((sum, c) => sum + (c.total_waitlist || 0), 0);
  $("admKpiStudents").textContent = ov.students.length;
  $("admKpiCourses").textContent = ov.courses.length;
  $("admKpiClasses").textContent = ov.classes.length;
  $("admKpiWaitTotal").textContent = totalWait;
  $("admConfigTag").textContent = `Ngưỡng k=${ov.config.k} · Trần n=${ov.config.n}`;

  $("admCoursesBody").innerHTML = ov.courses.map((c) => {
    const canOpen = c.total_waitlist > ov.config.k && c.added_class_count < ov.config.n;
    const hitLimit = c.added_class_count >= ov.config.n;
    const badge = canOpen
      ? `<span class="pill pill-pos">Đủ điều kiện</span>`
      : hitLimit
      ? `<span class="pill pill-neg">Chạm trần n</span>`
      : `<span class="pill">Ổn định</span>`;
    return `
      <tr>
        <td>
          <div class="cell-title">${esc(c.course_name || "(Trống)")}</div>
          <div class="cell-sub mono">${esc(c.course_id)}</div>
        </td>
        <td><span class="mono">${c.credits} TC</span> · ${esc(c.department_code)}</td>
        <td class="right mono">${c.open_class_count}</td>
        <td class="right mono">${c.added_class_count} / ${ov.config.n}</td>
        <td class="right mono"><strong>${c.total_waitlist}</strong></td>
        <td>${badge}</td>
        <td class="right">
          <button type="button" class="btn btn-secondary btn-xs" onclick="adminJumpOpen('${esc(c.course_id)}')">Mở lớp</button>
        </td>
      </tr>
    `;
  }).join("");
}

window.adminJumpOpen = function (courseId) {
  $("opCourse").value = courseId;
  switchView("adm-classes");
  switchInspectorTab("open");
  $("opClassId").focus();
};

function renderAdminRoster(filterQuery = "") {
  const ov = state.overview;
  if (!ov) return;
  const q = filterQuery.trim().toLowerCase();
  const list = q
    ? ov.students.filter((s) =>
        s.student_id.toLowerCase().includes(q) || s.full_name.toLowerCase().includes(q) || s.major_code.toLowerCase().includes(q)
      )
    : ov.students;
  $("admStudentList").innerHTML = list.length
    ? list.map((s) => `
        <button type="button" class="roster-item ${s.student_id === state.selectedAdminStudentId ? "active" : ""}"
                onclick="selectAdminStudent('${esc(s.student_id)}')">
          <span class="roster-info">
            <span class="cell-title">${esc(s.full_name)}</span>
            <span class="cell-sub mono">${esc(s.student_id)} · ${esc(s.major_code)}</span>
          </span>
          <span class="pill ${s.current_credits > s.max_credits ? "pill-neg" : "pill-accent"} mono">${s.current_credits}/${s.max_credits}</span>
        </button>
      `).join("")
    : `<div class="empty-state">Không tìm thấy sinh viên</div>`;
}

window.selectAdminStudent = async function (sid) {
  state.selectedAdminStudentId = sid;
  $("spStudent").value = sid;
  renderAdminRoster($("admStudentSearchInput")?.value || "");
  await loadAdminStudentDetail(sid);
};

async function loadAdminStudentDetail(sid) {
  if (!sid) return;
  const res = await runCmd("student", [sid], false);
  if (res.status !== "FOUND") return;
  const s = res.data;
  $("admStuName").textContent = s.full_name;
  $("admStuSub").textContent = `${s.student_id} · ${s.major_code} · ${s.cohort} · ${s.email}`;
  $("admStuCreditsBadge").textContent = `${s.current_credits} / ${s.max_credits} TC`;
  $("admStuCreditsBadge").className = `pill ${s.current_credits > s.max_credits ? "pill-neg" : "pill-accent"} mono`;

  $("admStuEnrolled").innerHTML = s.enrolled.length
    ? s.enrolled.map((e) => `
        <div class="item-row">
          <div>
            <div class="cell-title">${esc(e.course_name)} <span class="cc-code">${esc(e.class_id)}</span> ${e.is_special ? `<span class="pill pill-warn">Đặc cách</span>` : ""}</div>
            <div class="cell-sub">${esc(e.schedule)} · ${e.credits} TC${e.is_special ? ` · ${esc(e.special_reason)}` : ""}</div>
          </div>
        </div>
      `).join("")
    : `<div class="empty-state">Chưa đăng ký lớp nào</div>`;

  $("admStuWaitlisted").innerHTML = s.waitlisted.length
    ? s.waitlisted.map((w) => `
        <div class="item-row">
          <div>
            <div class="cell-title">${esc(w.course_name || "")} <span class="cc-code">${esc(w.class_id)}</span></div>
            <div class="cell-sub mono">Vào chờ lúc ${esc(w.timestamp)}</div>
          </div>
        </div>
      `).join("")
    : `<div class="empty-state">Không có lớp đang chờ</div>`;
}

function renderAdminClassesTable() {
  const ov = state.overview;
  if (!ov) return;
  const activeCapId = $("capClass")?.value || "";
  $("admClassCount").textContent = `${ov.classes.length} lớp`;
  $("admClassesBody").innerHTML = ov.classes.map((c) => {
    const ratio = c.max_capacity > 0 ? Math.min(100, Math.round((c.enrolled_count / c.max_capacity) * 100)) : 100;
    const tone = c.enrolled_count > c.max_capacity ? "over" : c.available_slots === 0 ? "full" : "";
    const isSel = c.class_id === activeCapId;
    return `
      <tr class="clickable-row ${isSel ? "is-selected" : ""}" onclick="adminSelectClassRow('${esc(c.class_id)}', ${c.max_capacity})">
        <td>
          <div class="cell-title">${esc(c.course_name)} ${c.is_added ? `<span class="pill pill-accent">Mở thêm</span>` : ""}</div>
          <div class="cell-sub mono">${esc(c.class_id)}${c.special_count > 0 ? ` · +${c.special_count} đặc cách` : ""}</div>
        </td>
        <td>
          <div class="mono nowrap" style="font-size:12.5px">${esc(c.schedule)}</div>
          <div class="cell-sub">${esc(c.room)} · ${esc(c.lecturer)}</div>
        </td>
        <td style="min-width:136px">
          <div class="seat-top"><span class="mono">${c.enrolled_count}/${c.max_capacity}</span><span class="${c.available_slots > 0 ? "seat-free" : "seat-full"}">Trống ${c.available_slots}</span></div>
          <div class="seat-bar"><div class="seat-bar-fill ${tone}" style="width:${ratio}%"></div></div>
        </td>
        <td class="right mono"><strong>${c.waitlist_count}</strong></td>
        <td class="right">
          <button type="button" class="btn btn-secondary btn-xs" onclick="event.stopPropagation(); adminFillCapacity('${esc(c.class_id)}', ${c.max_capacity + 2})">Sĩ số</button>
        </td>
      </tr>
    `;
  }).join("");
}

window.adminSelectClassRow = function (classId, currentCap) {
  switchInspectorTab("cap");
  $("capClass").value = classId;
  $("capNew").value = currentCap;
  updateCapPreview(false);
  renderAdminClassesTable();
};

window.adminFillCapacity = function (classId, suggestedCap) {
  switchInspectorTab("cap");
  $("capClass").value = classId;
  $("capNew").value = suggestedCap;
  updateCapPreview(false);
  renderAdminClassesTable();
  $("capNew").focus();
};

function renderLogs() {
  if ($("tbLogCount")) $("tbLogCount").textContent = state.logs.length;
  const list = $("engineLogList");
  if (!list) return;
  if (!state.logs.length) {
    list.innerHTML = `<div class="empty-state">Chưa có lệnh nào được thực thi</div>`;
    return;
  }
  list.innerHTML = state.logs.map((l) => `
    <div class="log-item">
      <div class="log-head">
        <div>
          <span class="pill ${pillClass(l.status)} mono">${esc(l.status)}</span>
          <code style="margin-left:8px">${esc(l.cmd)}</code>
        </div>
        <div class="cell-sub mono">${esc(l.time)} · ${l.ms.toFixed(2)} ms</div>
      </div>
      <details>
        <summary class="cell-sub" style="cursor:pointer;margin-top:6px">Chi tiết JSON</summary>
        <pre class="log-pre">${esc(JSON.stringify(l.payload, null, 2))}</pre>
      </details>
    </div>
  `).join("");
}

// =========================================================================
// 6. EVENT BINDINGS
// =========================================================================

document.querySelectorAll(".role-tab").forEach((tab) => {
  tab.addEventListener("click", () => {
    document.querySelectorAll(".role-tab").forEach((t) => {
      const active = t === tab;
      t.classList.toggle("active", active);
      t.setAttribute("aria-selected", String(active));
    });
    const isStu = tab.dataset.loginRole === "student";
    $("studentLoginForm").classList.toggle("hidden", !isStu);
    $("adminLoginForm").classList.toggle("hidden", isStu);
    $("loginCrest").classList.toggle("admin", !isStu);
  });
});

$("studentLoginForm").addEventListener("submit", (e) => {
  e.preventDefault();
  loginAsStudent($("loginStudentId").value);
});

$("adminLoginForm").addEventListener("submit", (e) => {
  e.preventDefault();
  loginAsAdmin($("loginAdminName").value);
});

$("btnLogout").addEventListener("click", logoutToGateway);

document.querySelectorAll(".tb-link").forEach((btn) => {
  btn.addEventListener("click", () => switchView(btn.dataset.view));
});

$("btnOpenFullSchedule").addEventListener("click", () => switchView("stu-schedule"));

document.querySelectorAll(".insp-tab").forEach((tab) => {
  tab.addEventListener("click", () => switchInspectorTab(tab.dataset.insp));
});

$("feedbackClose").addEventListener("click", () => $("feedbackBanner").classList.add("hidden"));

// Student filters & search
document.querySelectorAll(".day-chip").forEach((chip) => {
  chip.addEventListener("click", () => {
    document.querySelectorAll(".day-chip").forEach((c) => c.classList.remove("active"));
    chip.classList.add("active");
    state.selectedDay = Number(chip.dataset.day);
    applyFilter(true);
  });
});

let prefixTimer = null;
$("prefixInput").addEventListener("input", () => {
  clearTimeout(prefixTimer);
  prefixTimer = setTimeout(doPrefixSearch, 150);
});
$("btnPrefixSearch").addEventListener("click", doPrefixSearch);

$("filterForm").addEventListener("submit", (e) => {
  e.preventDefault();
  applyFilter(true);
});

$("btnShowAllClasses").addEventListener("click", () => {
  state.selectedDay = 0;
  $("filterMinCr").value = "2";
  $("filterMaxCr").value = "4";
  $("filterDept").value = "";
  $("prefixInput").value = "";
  $("prefixDrawer").classList.add("hidden");
  document.querySelectorAll(".day-chip").forEach((c) => c.classList.toggle("active", c.dataset.day === "0"));
  refreshAll(false);
});

$("suggestForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const crs = $("suggestCourse").value;
  const ex = $("suggestExclude").value.trim();
  const args = ex ? [state.activeStudentId, crs, ex] : [state.activeStudentId, crs];
  const res = await runCmd("suggest", args);
  if (res.status === "OK") {
    $("suggestMeta").textContent = res.items.length
      ? `${res.items.length} lớp thay thế phù hợp`
      : res.message;
    $("suggestResults").innerHTML = renderSuggestionCards(res.items, "register");
  } else {
    $("suggestMeta").textContent = res.message || statusLabel(res.status);
    $("suggestResults").innerHTML = "";
  }
});

$("stuClassLookupForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const res = await runCmd("class", [$("stuLookupClassId").value]);
  if (res.status === "FOUND") {
    const c = res.data;
    $("stuLookupResult").innerHTML = `<div class="result-box">
      <div class="cell-title">${esc(c.course_name)} <span class="cc-code">${esc(c.class_id)}</span></div>
      <div class="cell-sub" style="margin-top:6px">${esc(c.course_id)} · ${c.credits} TC · ${esc(c.department_code)} · ${esc(c.lecturer)}</div>
      <div class="cell-sub"><span class="mono">${esc(c.schedule)}</span> · ${esc(c.room)} · Sĩ số <strong>${c.enrolled_count}/${c.max_capacity}</strong> (Trống ${c.available_slots}, Chờ ${c.waitlist_count})</div>
    </div>`;
  } else {
    $("stuLookupResult").innerHTML = `<div class="result-box"><span class="pill ${pillClass(res.status)}">${esc(statusLabel(res.status))}</span> ${esc(res.message)}</div>`;
  }
});

// Modals
function closeTransfer() {
  $("transferModal").classList.add("hidden");
  state.transferCtx = null;
  if (state.lastModalOpener?.focus) state.lastModalOpener.focus();
  state.lastModalOpener = null;
}

function closeAlt() {
  if ($("altModal").classList.contains("hidden")) return;
  $("altModal").classList.add("hidden");
  if (state.lastModalOpener?.focus) state.lastModalOpener.focus();
  state.lastModalOpener = null;
}

$("closeTransferModal").addEventListener("click", closeTransfer);
$("cancelTransferBtn").addEventListener("click", closeTransfer);
$("transferModal").querySelector(".modal-backdrop").addEventListener("click", closeTransfer);
$("confirmTransferBtn").addEventListener("click", async () => {
  if (!state.transferCtx) return;
  const target = $("transferTargetInput").value.trim();
  const oldId = state.transferCtx.oldClassId;
  closeTransfer();
  await window.directTransfer(oldId, target);
});

$("closeAltModal").addEventListener("click", closeAlt);
$("altModal").querySelector(".modal-backdrop").addEventListener("click", closeAlt);

document.addEventListener("keydown", (e) => {
  if (e.key === "Escape") {
    if (!$("transferModal").classList.contains("hidden")) closeTransfer();
    if (!$("altModal").classList.contains("hidden")) closeAlt();
  }
  if (e.key === "/" && state.role === "student" && !["INPUT", "TEXTAREA", "SELECT"].includes(document.activeElement?.tagName)) {
    const inp = $("prefixInput");
    if (inp && $("view-stu-catalog").classList.contains("active")) {
      e.preventDefault();
      inp.focus();
    }
  }
});

// Admin controls
$("btnSaveCsv").addEventListener("click", async () => {
  const res = await runCmd("save", []);
  showFeedback(res, "Lưu dữ liệu CSV");
});

$("btnReloadCsv").addEventListener("click", async () => {
  const res = await runCmd("reload", []);
  showFeedback({ status: res.status, message: res.status === "OK" ? "Đã nạp lại dữ liệu từ CSV" : res.message });
  await refreshAll(false);
});

$("btnAdminQuickOpen").addEventListener("click", () => {
  switchView("adm-classes");
  switchInspectorTab("open");
  $("opClassId").focus();
});

$("admStudentSearchInput").addEventListener("input", () => {
  renderAdminRoster($("admStudentSearchInput").value);
});

$("admStudentSearchForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const key = $("admStudentSearchInput").value.trim();
  if (!key) {
    renderAdminRoster("");
    return;
  }
  const res = await runCmd("student", [key]);
  if (res.status === "FOUND") {
    await window.selectAdminStudent(res.data.student_id);
  } else {
    showFeedback(res, "Tra cứu sinh viên");
  }
});

$("specialForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const sid = $("spStudent").value;
  const res = await runCmd("special", [sid, $("spClass").value, $("spReason").value]);
  showFeedback(res, "Ghi danh đặc cách");
  if (res.status === "ENROLLED_SPECIAL") $("spReason").value = "";
  state.selectedAdminStudentId = sid;
  await refreshAll(false);
});

$("capClass").addEventListener("change", () => {
  updateCapPreview(true);
  renderAdminClassesTable();
});

$("capacityForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const res = await runCmd("capacity", [$("capClass").value, $("capNew").value]);
  showFeedback(res, "Điều chỉnh sĩ số");
  await refreshAll(false);
});

$("openClassForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const startMin = String(timeToMinutes($("opStartTime").value));
  const endMin = String(timeToMinutes($("opEndTime").value));
  const res = await runCmd("open", [
    $("opCourse").value,
    $("opClassId").value,
    $("opLecturer").value,
    $("opDay").value,
    startMin,
    endMin,
    $("opRoom").value,
    $("opCap").value,
  ]);
  showFeedback(res, "Mở thêm lớp mới");
  if (res.status === "CLASS_CREATED") $("opClassId").value = "";
  await refreshAll(false);
});

$("btnClearLogs").addEventListener("click", () => {
  state.logs = [];
  renderLogs();
});

// Boot
initLoginGateway();
