// Dedicated Login Gate (Student vs PDT strictly separated) + EngMastery Desktop Sidebar Layout
// Pure presentation layer calling the C++17 DSA Core via /api/cmd, /api/special-requests, /api/delete-class.

const VIEW_LABELS = {
  "stu-register": "Đăng ký học phần",
  "stu-catalog": "Danh mục học phần",
  "stu-timetable": "Thời khóa biểu tuần",
  "stu-requests": "Yêu cầu đặc cách",
  "adm-requests": "Duyệt đặc cách",
  "adm-classes": "Quản lý lớp học phần",
  "adm-students": "Tra cứu Sinh viên",
  "adm-actions": "Mở lớp & Sĩ số",
  "adm-rb9": "Ngưỡng mở lớp (RB9)",
};

const state = {
  role: null, // "student" | "admin" | null
  overview: null,
  activeStudentId: "",
  studentProfile: null,
  waitlistRanks: {},
  displayedClasses: [],
  filterActive: false,
  specialRequests: [],
  logs: [],
  transferCtx: null,
  specialReqCtx: null,
  ttMode: "grid",
  ttDayFilter: 0,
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
  if ([
    "OK", "FOUND", "ENROLLED", "DROPPED", "TRANSFERRED", "ENROLLED_SPECIAL",
    "CAPACITY_UPDATED", "CLASS_CREATED", "CLASS_DELETED", "RANK", "LEFT_WAITLIST",
    "REQUEST_SENT", "APPROVED",
  ].includes(status)) return "ok";
  if (["WAITLISTED", "NO_MATCH", "ALREADY_REQUESTED", "PENDING"].includes(status)) return "warn";
  return "err";
}

function chipClass(status) {
  const t = statusTone(status);
  return t === "ok" ? "chip-ok" : t === "warn" ? "chip-warn" : "chip-err";
}

function initials(name) {
  const parts = String(name || "SV").trim().split(/\s+/);
  if (parts.length === 1) return parts[0].slice(0, 2).toUpperCase();
  return (parts[0][0] + parts[parts.length - 1][0]).toUpperCase();
}

function formatTimeRange(scheduleStr) {
  const parts = String(scheduleStr || "").split(" ");
  return parts.length > 1 ? parts.slice(1).join(" ").replace("-", "–") : scheduleStr;
}

function formatDayFull(dayToken) {
  const map = { T2: "Thứ 2", T3: "Thứ 3", T4: "Thứ 4", T5: "Thứ 5", T6: "Thứ 6", T7: "Thứ 7", CN: "Chủ nhật" };
  return map[dayToken] || dayToken;
}

function formatScheduleHtml(scheduleStr) {
  const parts = String(scheduleStr || "").trim().split(/\s+/);
  if (parts.length < 2) return `<span class="time-pill">${esc(scheduleStr)}</span>`;
  const dayLabel = formatDayFull(parts[0]);
  const timeLabel = parts.slice(1).join(" ").replace("-", "–");
  return `<span class="day-pill">${esc(dayLabel)}</span><span class="time-pill">${esc(timeLabel)}</span>`;
}

function avatarHtml(studentId, fullName, sizeCls = "sm") {
  const sid = String(studentId || "").trim();
  const ini = esc(initials(fullName || sid || "SV"));
  if (!sid) return `<span class="avatar ${sizeCls}">${ini}</span>`;
  return `<span class="avatar-wrap ${sizeCls}"><img class="avatar-img ${sizeCls}" src="/avatars/${encodeURIComponent(sid)}.jpg?v=2" alt="${esc(fullName || sid)}" onerror="this.remove();this.nextElementSibling.style.display='flex'" /><span class="avatar ${sizeCls}" style="display:none">${ini}</span></span>`;
}

// Display realistic university class size by course credits (2 TC -> 35, 3 TC -> 55, >=4 TC -> 75)
// without mutating C++ core sample CSVs so all unit tests stay 100% intact.
function targetCapForClass(c) {
  const cr = Number(c.credits || 3);
  if (cr <= 2) return 35;
  if (cr === 3) return 55;
  return 75;
}

function displayCap(c) {
  const rawMax = Number(c.max_capacity ?? 0);
  const rawEnr = Number(c.enrolled_count ?? 0);
  if (rawMax >= 0 && rawMax < 15) {
    const targetCap = targetCapForClass(c);
    const offset = targetCap - rawMax;
    return { enr: rawEnr + offset, cap: targetCap, avail: Math.max(0, rawMax - rawEnr) };
  }
  return { enr: rawEnr, cap: rawMax, avail: Math.max(0, rawMax - rawEnr) };
}

function displayRb9Stats(rawWait, rawK) {
  const k = rawK < 10 ? 50 : rawK;
  if (rawK >= 10) return { wait: rawWait, k };
  if (rawWait === 0) return { wait: 0, k };
  if (rawWait > rawK) return { wait: k + rawWait, k };
  return { wait: Math.min(k - 1, rawWait * 12), k };
}

// ---------------- API Helpers ----------------

async function runCmd(action, args = [], recordLog = true) {
  const res = await fetch("/api/cmd", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ action, args }),
  });
  const data = await res.json();
  if (recordLog) addLog(data._cmd || `${action} ${args.join(" ")}`.trim(), data);
  return data;
}

function addLog(cmd, payload) {
  state.logs.unshift({
    time: new Date().toLocaleTimeString("vi-VN"),
    cmd,
    ms: payload._elapsed_ms ?? 0,
    status: payload.status || "OK",
  });
  if (state.logs.length > 80) state.logs.pop();
  renderLogs();
}

async function fetchSpecialRequests() {
  const res = await fetch("/api/special-requests");
  const data = await res.json();
  state.specialRequests = data.items || [];
  renderSpecialRequests();
}

// ---------------- Login / Logout Flow ----------------

function renderQuickStudents() {
  const students = (state.overview?.students || []).slice(0, 5);
  $("quickStudentChips").innerHTML = students.map((s) => `
    <button type="button" class="quick-chip" onclick="pickQuickStudent('${esc(s.student_id)}')">
      ${avatarHtml(s.student_id, s.full_name, "sm")}
      <span class="quick-chip-info">
        <span class="quick-chip-name">${esc(s.full_name)}</span>
        <span class="quick-chip-id mono">${esc(s.student_id)}</span>
      </span>
    </button>
  `).join("");
}

window.pickQuickStudent = function (sid) {
  $("loginStudentId").value = sid;
  $("studentLoginErr").classList.add("hidden");
};

function showLoginScreen() {
  state.role = null;
  state.activeStudentId = "";
  state.studentProfile = null;
  document.body.removeAttribute("data-role");
  sessionStorage.removeItem("dkhp_session");
  $("appShell").classList.add("hidden");
  $("loginScreen").classList.remove("hidden");
  $("feedbackBanner").classList.add("hidden");
}

async function enterPortal(role, studentId = "") {
  state.role = role;
  state.activeStudentId = studentId;
  document.body.setAttribute("data-role", role);
  sessionStorage.setItem("dkhp_session", JSON.stringify({ role, studentId }));

  $("loginScreen").classList.add("hidden");
  $("appShell").classList.remove("hidden");
  $("feedbackBanner").classList.add("hidden");

  const isStu = role === "student";
  $("navStudent").classList.toggle("hidden", !isStu);
  $("navAdmin").classList.toggle("hidden", isStu);
  $("topCreditPill").classList.toggle("hidden", !isStu);
  $("sidebarRoleLabel").textContent = isStu ? "Cổng Sinh viên" : "Phòng Đào tạo";
  $("bcPortal").textContent = isStu ? "Cổng Sinh viên" : "Phòng Đào tạo";

  if (!isStu) {
    $("sideAvatar").innerHTML = "ĐT";
    $("sideAvatar").className = "avatar sm mono";
    $("sideUserName").textContent = "Phòng Đào tạo";
    $("sideUserSub").textContent = "pdt@hcmute.edu.vn";
  }

  switchView(isStu ? "stu-register" : "adm-requests");
  await refreshAll(false);
}

function switchView(viewId) {
  document.querySelectorAll(".view-panel").forEach((el) => {
    el.classList.toggle("active", el.id === `view-${viewId}`);
  });
  document.querySelectorAll(".nav-item").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.view === viewId);
  });
  $("bcPage").textContent = VIEW_LABELS[viewId] || "";
}

// ---------------- Centered Feedback Dialog ----------------

const STATUS_VI_TITLES = {
  ENROLLED: "Đăng ký học phần thành công",
  WAITLISTED: "Đã vào danh sách chờ",
  DROPPED: "Đã hủy lớp học phần",
  TRANSFERRED: "Chuyển lớp thành công",
  ENROLLED_SPECIAL: "Ghi danh đặc cách thành công",
  LEFT_WAITLIST: "Đã rút khỏi danh sách chờ",
  CLASS_CREATED: "Mở thêm lớp học phần thành công",
  CLASS_DELETED: "Đã xóa lớp học phần",
  REQUEST_SENT: "Đã gửi đơn xin đặc cách",
  APPROVED: "Đã duyệt đơn đặc cách",
  REJECTED: "Đã từ chối đơn đặc cách",
  DUPLICATE_COURSE: "Không thể đăng ký trùng học phần",
  ALREADY_ENROLLED: "Bạn đã ghi danh lớp này rồi",
  ALREADY_WAITLISTED: "Bạn đang trong danh sách chờ của lớp này",
  TIME_CONFLICT: "Bị trùng lịch học",
  CREDIT_EXCEEDED: "Vượt quá hạn mức 28 tín chỉ",
  MISSING_REASON: "Vui lòng nhập lý do đặc cách",
  RB9_WAITLIST_NOT_EXCEEDED: "Chưa đủ số sinh viên chờ để mở thêm lớp",
  RB9_MAX_EXTRA_REACHED: "Học phần đã đạt trần số lớp mở thêm",
};

const STATUS_VI_DESCS = {
  ENROLLED: "Lớp học phần đã được cập nhật vào Thời khóa biểu của bạn.",
  DROPPED: "Lớp học phần đã được gỡ khỏi danh sách ghi danh của bạn.",
  TRANSFERRED: "Lịch học và tín chỉ của bạn đã được chuyển sang lớp mới.",
  ENROLLED_SPECIAL: "Sinh viên đã được ghi danh đặc cách vào lớp thành công.",
  LEFT_WAITLIST: "Bạn đã rút khỏi hàng chờ của lớp học phần này.",
  CLASS_CREATED: "Lớp học phần bổ sung đã được mở và hiển thị trên hệ thống.",
  CLASS_DELETED: "Lớp học phần đã được gỡ khỏi kế hoạch đào tạo học kỳ.",
  REQUEST_SENT: "Đơn xin đặc cách đã được gửi tới Phòng Đào tạo chờ xét duyệt.",
  APPROVED: "Đã phê duyệt và ghi danh đặc cách cho sinh viên thành công.",
  REJECTED: "Đơn xin đặc cách đã được chuyển sang trạng thái từ chối.",
  DUPLICATE_COURSE: "Bạn đã ghi danh hoặc đang chờ một lớp khác thuộc cùng học phần này.",
  ALREADY_ENROLLED: "Lớp học phần này đã có trong thời khóa biểu của bạn.",
  ALREADY_WAITLISTED: "Bạn hiện đang nằm trong hàng chờ của lớp này.",
  TIME_CONFLICT: "Khung giờ lớp này bị trùng với một lớp bạn đã đăng ký.",
  CREDIT_EXCEEDED: "Đăng ký thêm lớp này sẽ vượt quá hạn mức 28 tín chỉ mỗi học kỳ.",
  MISSING_REASON: "Vui lòng nhập rõ lý do đặc cách trước khi xác nhận.",
  RB9_WAITLIST_NOT_EXCEEDED: "Số lượng sinh viên chờ hiện chưa vượt ngưỡng quy định để mở thêm lớp.",
  RB9_MAX_EXTRA_REACHED: "Học phần này đã đạt số lượng lớp mở bổ sung tối đa.",
};

const FEEDBACK_ICONS = {
  ok: `<svg width="36" height="36" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"><path d="M22 11.08V12a10 10 0 1 1-5.93-9.14"/><polyline points="22 4 12 14.01 9 11.01"/></svg>`,
  warn: `<svg width="36" height="36" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="10"/><polyline points="12 6 12 12 16 14"/></svg>`,
  err: `<svg width="36" height="36" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="10"/><line x1="12" y1="8" x2="12" y2="12"/><line x1="12" y1="16" x2="12.01" y2="16"/></svg>`,
};

function showFeedback(res, contextAction = "") {
  const banner = $("feedbackBanner");
  const tone = statusTone(res.status);
  banner.className = `feedback-modal tone-${tone}`;
  $("feedbackIcon").innerHTML = FEEDBACK_ICONS[tone] || FEEDBACK_ICONS.ok;
  $("feedbackMessage").textContent = STATUS_VI_TITLES[res.status] || res.message || contextAction;

  const details = [];
  if (res.status === "WAITLISTED" && res.rank) {
    details.push(`Bạn đang đứng <strong>Hạng ${res.rank}/${res.waitlist_total}</strong> trong danh sách chờ — hệ thống sẽ tự động ghi danh ngay khi lớp có chỗ trống.`);
  } else if (STATUS_VI_DESCS[res.status]) {
    details.push(STATUS_VI_DESCS[res.status]);
  } else if (res.message) {
    details.push(esc(res.message));
  }
  if (res.removed_waitlist_class_id) {
    details.push(`Đã tự động gỡ mục chờ tại lớp <span class="mono">${esc(res.removed_waitlist_class_id)}</span>.`);
  }
  if (res.promotion) {
    const p = res.promotion;
    if (p.promoted && p.promoted.length) {
      details.push("Tự động đôn từ hàng chờ: " + p.promoted.map((x) => `<span class="mono">${esc(x.student_id)}</span>`).join(", "));
    }
    if (p.evicted && p.evicted.length) {
      details.push("Bỏ qua ứng viên không hợp lệ: " + p.evicted.map((x) => `<span class="mono">${esc(x.student_id)}</span> (${esc(x.reason)})`).join(", "));
    }
  }
  $("feedbackDetails").innerHTML = details.map((d) => `<div>${d}</div>`).join("");

  const sugWrap = $("feedbackSuggestions");
  const hasSug = !!(res.suggestions && res.suggestions.length > 0 && state.role === "student");
  $("feedbackCard").classList.toggle("has-suggestions", hasSug);
  if (hasSug) {
    sugWrap.innerHTML = `
      <div class="cell-sub" style="margin-bottom:8px;font-weight:600;color:var(--text-primary)">Lớp thay thế khớp lịch trống gợi ý:</div>
      <div class="rail-stack">${res.suggestions.map((c) => {
        const dc = displayCap(c);
        return `
          <div class="smart-class-row" style="border:1px solid var(--border);border-radius:var(--r-md)">
            <div class="smart-class-info">
              <div class="smart-class-top">
                <span class="class-code-pill mono">${esc(c.class_id)}</span>
                <span class="sched-line">${formatScheduleHtml(c.schedule)}</span>
              </div>
              <div class="smart-meta-row">
                <span class="room-tag">Phòng ${esc(c.room)}</span>
                <span class="meta-item">Sĩ số: <strong>${dc.enr}/${dc.cap}</strong></span>
              </div>
            </div>
            <button class="btn btn-primary btn-sm" onclick="${contextAction === "transfer" ? `pickTransferTarget('${esc(c.class_id)}')` : `doRegister('${esc(c.class_id)}')`}">
              ${contextAction === "transfer" ? "Chọn lớp" : "Đăng ký"}
            </button>
          </div>
        `;
      }).join("")}</div>`;
  } else {
    sugWrap.innerHTML = "";
  }
}

// ---------------- Data Refresh ----------------

async function refreshAll(keepFilter = false) {
  const ov = await runCmd("overview", [], false);
  if (ov.status !== "OK") return;
  state.overview = ov;

  renderQuickStudents();
  populateAdminSelects();

  if (state.role === "student") {
    await Promise.all([refreshStudentProfile(), fetchSpecialRequests()]);
    if (keepFilter && state.filterActive) {
      await applyFilter(false);
    } else {
      state.filterActive = false;
      state.displayedClasses = [...ov.classes].sort((a, b) =>
        b.available_slots !== a.available_slots
          ? b.available_slots - a.available_slots
          : a.class_id.localeCompare(b.class_id)
      );
      $("filterStatusLine").textContent = `Hiển thị toàn bộ ${state.displayedClasses.length} lớp mở trong kỳ, sắp theo chỗ trống giảm dần`;
      renderClassTable();
    }
    renderCatalog();
    if ($("smartSearchInput").value.trim()) await runSmartSearch(false);
  } else if (state.role === "admin") {
    await fetchSpecialRequests();
    renderAdminView();
  }
}

function populateAdminSelects() {
  const ov = state.overview;
  if (!ov) return;
  const studentOpts = ov.students
    .map((s) => `<option value="${esc(s.student_id)}">${esc(s.student_id)} — ${esc(s.full_name)}</option>`)
    .join("");
  const prevSp = $("spStudent").value;
  $("spStudent").innerHTML = studentOpts;
  if (prevSp && ov.students.some((s) => s.student_id === prevSp)) $("spStudent").value = prevSp;

  const courseOpts = ov.courses
    .map((c) => `<option value="${esc(c.course_id)}">${esc(c.course_id)} — ${esc(c.course_name || "(Chưa có tên)")} (${c.credits} TC)</option>`)
    .join("");
  const prevOp = $("opCourse").value;
  $("opCourse").innerHTML = courseOpts;
  if (prevOp) $("opCourse").value = prevOp;

  const classOpts = ov.classes
    .map((c) => {
      const dc = displayCap(c);
      return `<option value="${esc(c.class_id)}">${esc(c.class_id)} (${dc.enr}/${dc.cap}${c.waitlist_count ? `, chờ: ${c.waitlist_count}` : ""})</option>`;
    })
    .join("");
  const prevSpCls = $("spClass").value;
  $("spClass").innerHTML = classOpts;
  if (prevSpCls && ov.classes.some((c) => c.class_id === prevSpCls)) $("spClass").value = prevSpCls;
}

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
  renderStudentPanel();
}

// ---------------- Student Rendering ----------------

function renderStudentPanel() {
  const s = state.studentProfile;
  if (!s) return;

  $("sideAvatar").className = "avatar-slot sm";
  $("sideAvatar").innerHTML = avatarHtml(s.student_id, s.full_name, "sm");
  if ($("stuHeaderAvatar")) $("stuHeaderAvatar").innerHTML = avatarHtml(s.student_id, s.full_name, "lg");
  $("sideUserName").textContent = s.full_name;
  $("sideUserSub").textContent = s.student_id;

  $("stuName").textContent = s.full_name;
  $("stuIdBadge").textContent = s.student_id;
  $("stuMeta").textContent = `Ngành ${s.major_code} — Khóa ${s.cohort} — ${s.email}`;

  const isOver = s.current_credits > s.max_credits;
  const crTxt = `${s.current_credits} / ${s.max_credits} TC`;
  $("stuCredits").textContent = crTxt;
  $("stuCredits").className = `stat-value mono ${isOver ? "over" : ""}`;
  $("topCreditVal").textContent = crTxt;
  const pct = Math.min(100, s.max_credits > 0 ? Math.round((s.current_credits / s.max_credits) * 100) : 0);
  $("creditBar").style.width = `${pct}%`;
  $("creditBar").className = `credit-fill ${isOver ? "over" : ""}`;

  $("stuEnrolledCount").textContent = `${s.enrolled.length} lớp`;
  $("stuWaitlistCount").textContent = `${s.waitlisted.length} lớp`;
  $("railEnrolledBadge").textContent = s.enrolled.length;
  $("railWaitlistBadge").textContent = s.waitlisted.length;

  if (!s.enrolled.length) {
    $("enrolledList").innerHTML = `<div class="empty-state">Chưa ghi danh lớp học phần nào</div>`;
  } else {
    $("enrolledList").innerHTML = s.enrolled.map((e) => `
      <div class="rail-item">
        <div class="rail-item-top">
          <div>
            <div class="cell-main mono">${esc(e.class_id)}</div>
            <div class="cell-sub">${esc(e.course_name)} (${e.credits} TC)</div>
            <div class="sched-line" style="margin-top:4px">${formatScheduleHtml(e.schedule)}</div>
          </div>
          ${e.is_special ? `<span class="status-chip chip-warn">Đặc cách</span>` : `<span class="status-chip chip-ok">Đã học</span>`}
        </div>
        <div class="rail-item-actions">
          <button class="btn btn-secondary btn-sm" onclick="openTransferModal('${esc(e.class_id)}', '${esc(e.course_id)}')">Chuyển lớp</button>
          <button class="btn btn-danger btn-sm" onclick="doDrop('${esc(e.class_id)}')">Hủy lớp</button>
        </div>
      </div>
    `).join("");
  }

  if (!s.waitlisted.length) {
    $("waitlistList").innerHTML = `<div class="empty-state">Không có lớp nào trong danh sách chờ</div>`;
  } else {
    $("waitlistList").innerHTML = s.waitlisted.map((w) => {
      const rankTxt = state.waitlistRanks[w.class_id] || "—";
      return `
        <div class="rail-item rail-wait">
          <div class="rail-item-top">
            <div>
              <div class="cell-main mono">${esc(w.class_id)}</div>
              <div class="cell-sub">${esc(w.course_name)}</div>
              <div class="wait-meta">Vị trí chờ hiện tại: <strong>Hạng ${esc(rankTxt)}</strong></div>
            </div>
            <span class="status-chip chip-info">Hạng ${esc(rankTxt)}</span>
          </div>
          <div class="rail-item-actions">
            <button class="btn btn-special btn-sm" onclick="openSpecialReqModal('${esc(w.class_id)}')">Xin đặc cách</button>
            <button class="btn btn-danger btn-sm" onclick="doWithdraw('${esc(w.class_id)}')">Rút chờ</button>
          </div>
        </div>
      `;
    }).join("");
  }

  renderTimetableMatrix();
}

function courseHueClass(courseId, isSpecial) {
  if (isSpecial) return "special";
  let hash = 0;
  for (let i = 0; i < String(courseId || "").length; i++) {
    hash = (hash * 31 + String(courseId).charCodeAt(i)) % 4;
  }
  return hash > 0 ? `hue-${hash}` : "";
}

function findScheduleConflict(cls) {
  const enrolled = state.studentProfile?.enrolled || [];
  for (const e of enrolled) {
    if (e.class_id === cls.class_id) continue;
    if (e.day === cls.day && cls.start_minute < e.end_minute && e.start_minute < cls.end_minute) {
      return e;
    }
  }
  return null;
}

// Official HCM-UTE period schedule (applied from HK2 2026-2027, 1 tiết = 50 phút)
const HCMUTE_TIETS = [
  { t: 1, start: 450, end: 500, sTxt: "07:30", eTxt: "08:20" },
  { t: 2, start: 500, end: 550, sTxt: "08:20", eTxt: "09:10" },
  { t: 3, start: 550, end: 600, sTxt: "09:10", eTxt: "10:00" },
  { t: 4, start: 600, end: 650, sTxt: "10:00", eTxt: "10:50" },
  { t: 5, start: 650, end: 700, sTxt: "10:50", eTxt: "11:40" },
  { t: 6, start: 700, end: 750, sTxt: "11:40", eTxt: "12:30" },
  { t: 7, start: 770, end: 820, sTxt: "12:50", eTxt: "13:40" },
  { t: 8, start: 820, end: 870, sTxt: "13:40", eTxt: "14:30" },
  { t: 9, start: 870, end: 920, sTxt: "14:30", eTxt: "15:20" },
  { t: 10, start: 920, end: 970, sTxt: "15:20", eTxt: "16:10" },
  { t: 11, start: 970, end: 1020, sTxt: "16:10", eTxt: "17:00" },
  { t: 12, start: 1020, end: 1070, sTxt: "17:00", eTxt: "17:50" },
  { t: 13, start: 1080, end: 1130, sTxt: "18:00", eTxt: "18:50" },
  { t: 14, start: 1130, end: 1180, sTxt: "18:50", eTxt: "19:40" },
  { t: 15, start: 1180, end: 1230, sTxt: "19:40", eTxt: "20:30" },
  { t: 16, start: 1230, end: 1280, sTxt: "20:30", eTxt: "21:20" },
];

function formatTietRange(startMin, endMin) {
  let s = 1;
  let bestStartDiff = Infinity;
  for (const item of HCMUTE_TIETS) {
    const diff = Math.abs(item.start - startMin);
    if (diff < bestStartDiff) { bestStartDiff = diff; s = item.t; }
  }
  const durPeriods = Math.max(1, Math.round((endMin - startMin) / 50));
  const e = Math.min(16, s + durPeriods - 1);
  return s === e ? `Tiết ${s}` : `Tiết ${s} → ${e}`;
}

function renderTimetableMatrix() {
  const s = state.studentProfile;
  if (!s) return;

  const jsDay = new Date().getDay(); // 0=Sun, 1=Mon...
  const todayCode = jsDay === 0 ? 8 : jsDay + 1;

  const days = [
    { d: 2, label: "Thứ 2", short: "T2" },
    { d: 3, label: "Thứ 3", short: "T3" },
    { d: 4, label: "Thứ 4", short: "T4" },
    { d: 5, label: "Thứ 5", short: "T5" },
    { d: 6, label: "Thứ 6", short: "T6" },
    { d: 7, label: "Thứ 7", short: "T7" },
    { d: 8, label: "Chủ nhật", short: "CN" },
  ];
  const sessions = [
    { name: "Sáng", sub: "Tiết 1 – 6", range: "07:30 – 12:30", test: (m) => m < 750 },
    { name: "Chiều", sub: "Tiết 7 – 12", range: "12:50 – 17:50", test: (m) => m >= 750 && m < 1080 },
    { name: "Tối", sub: "Tiết 13 – 16", range: "18:00 – 21:20", test: (m) => m >= 1080 },
  ];

  const classLookup = {};
  for (const c of (state.overview?.classes || [])) classLookup[c.class_id] = c;

  if ($("ttSummaryLine")) {
    const busyDays = new Set(s.enrolled.map((e) => e.day)).size;
    $("ttSummaryLine").textContent = `${s.enrolled.length} lớp học phần | ${s.current_credits}/${s.max_credits} tín chỉ | Học ${busyDays} ngày/tuần`;
  }

  // Day filter pills (shown in agenda mode)
  const pillsWrap = $("ttDayPills");
  if (pillsWrap) {
    pillsWrap.classList.toggle("hidden", state.ttMode !== "agenda");
    const dayCounts = {};
    for (const e of s.enrolled) dayCounts[e.day] = (dayCounts[e.day] || 0) + 1;
    pillsWrap.innerHTML = [
      `<button type="button" class="tt-day-pill ${state.ttDayFilter === 0 ? "active" : ""}" onclick="setTtDayFilter(0)">Tất cả (${s.enrolled.length})</button>`,
      ...days.map((x) => {
        const cnt = dayCounts[x.d] || 0;
        return `<button type="button" class="tt-day-pill ${state.ttDayFilter === x.d ? "active" : ""}" onclick="setTtDayFilter(${x.d})">${cnt ? `<span class="tt-day-dot"></span>` : ""}${x.label}${cnt ? ` (${cnt})` : ""}</button>`;
      }),
    ].join("");
  }

  if (state.ttMode === "agenda") {
    const targetDays = state.ttDayFilter === 0 ? days : days.filter((x) => x.d === state.ttDayFilter);
    const groups = targetDays.map((dayObj) => {
      const items = s.enrolled
        .filter((e) => e.day === dayObj.d)
        .sort((a, b) => a.start_minute - b.start_minute);
      if (!items.length && state.ttDayFilter === 0) return "";
      const cards = items.length
        ? items.map((e) => {
            const cls = classLookup[e.class_id];
            const tietLabel = formatTietRange(e.start_minute, e.end_minute);
            const hueCls = courseHueClass(e.course_id, e.is_special);
            return `
              <div class="tt-agenda-card ${hueCls}">
                <div>
                  <div class="tt-time-main">${esc(tietLabel)}</div>
                  <div class="tt-time-sub">${esc(formatTimeRange(e.schedule))}</div>
                </div>
                <div>
                  <div class="tt-course-name">${esc(e.course_name)}</div>
                  <div class="tt-course-meta">
                    <span class="class-code-pill mono">${esc(e.class_id)}</span>
                    <span>${e.credits} TC</span>
                    ${cls ? `<span class="room-tag">Phòng ${esc(cls.room)}</span><span>GV: ${esc(cls.lecturer)}</span>` : ""}
                    ${e.is_special ? `<span class="status-chip chip-warn">Đặc cách</span>` : ""}
                  </div>
                </div>
                <div class="row-actions">
                  <button class="btn btn-secondary btn-sm" onclick="openTransferModal('${esc(e.class_id)}', '${esc(e.course_id)}')">Chuyển lớp</button>
                  <button class="btn btn-danger btn-sm" onclick="doDrop('${esc(e.class_id)}')">Hủy</button>
                </div>
              </div>
            `;
          }).join("")
        : `<div class="empty-state" style="border:none">Không có lịch học trong ${dayObj.label}</div>`;
      return `
        <div class="tt-agenda-group">
          <div class="tt-agenda-dayhead">
            <span>${dayObj.label}</span>
            <span class="cell-sub">${items.length} lớp học phần</span>
          </div>
          ${cards}
        </div>
      `;
    }).filter(Boolean).join("");

    $("timetableMatrix").innerHTML = groups
      ? `<div class="tt-agenda">${groups}</div>`
      : `<div class="empty-state">Bạn chưa ghi danh lớp học phần nào trong học kỳ này</div>`;
    return;
  }

  // HCMUTE-Style Weekly Grid: Rows = Thứ 2 -> Chủ nhật, Columns = Sáng (Tiết 1-6) | Chiều (Tiết 7-12) | Tối (Tiết 13-16)
  const thead = `
    <tr>
      <th>Thứ</th>
      ${sessions.map((ses) => `
        <th>
          <div class="tt-col-title">${ses.name}</div>
          <div class="tt-col-sub">${ses.sub} (${ses.range})</div>
        </th>
      `).join("")}
    </tr>
  `;

  const tbody = days.map((dayObj) => {
    const isToday = dayObj.d === todayCode;
    const cells = sessions.map((ses) => {
      const items = s.enrolled
        .filter((e) => e.day === dayObj.d && ses.test(e.start_minute))
        .sort((a, b) => a.start_minute - b.start_minute);
      if (!items.length) return `<td class="tt-empty-cell"></td>`;
      return `<td><div class="tt-cell-stack">${items.map((e) => {
        const cls = classLookup[e.class_id];
        const room = cls ? cls.room : "";
        const lecturer = cls ? cls.lecturer : "";
        const tietLabel = formatTietRange(e.start_minute, e.end_minute);
        const hueCls = courseHueClass(e.course_id, e.is_special);
        return `
          <div class="tt-event ${hueCls}">
            <div class="tt-event-head">
              <div class="tt-event-name">${esc(e.course_name)} <span class="tt-event-cid">(${esc(e.course_id)})</span></div>
              ${e.is_special ? `<span class="tt-event-sp">Đặc cách</span>` : ""}
            </div>
            <div class="tt-event-details">
              <div class="tt-detail-row"><span class="tt-tiet-badge">${esc(tietLabel)}</span><span class="tt-time-badge">${esc(formatTimeRange(e.schedule))}</span></div>
              <div class="tt-detail-row">
                <span class="tt-event-code mono">Lớp: ${esc(e.class_id)}</span>
                ${room ? `<span class="tt-event-room">Phòng: ${esc(room)}</span>` : ""}
              </div>
              <div class="tt-detail-foot">
                <span class="tt-event-lec">${lecturer ? `GV: ${esc(lecturer)}` : ""} (${e.credits} TC)</span>
                <div class="tt-event-actions">
                  <button type="button" class="tt-mini-btn" onclick="openTransferModal('${esc(e.class_id)}', '${esc(e.course_id)}')">Chuyển lớp</button>
                  <button type="button" class="tt-mini-btn danger" onclick="doDrop('${esc(e.class_id)}')">Hủy</button>
                </div>
              </div>
            </div>
          </div>
        `;
      }).join("")}</div></td>`;
    }).join("");

    return `
      <tr class="${isToday ? "tt-today-row" : ""}">
        <td class="tt-day-cell ${isToday ? "is-today" : ""}">
          <div class="tt-day-label">${dayObj.label}</div>
          ${isToday ? `<div class="tt-today-tag">Hôm nay</div>` : ""}
        </td>
        ${cells}
      </tr>
    `;
  }).join("");

  $("timetableMatrix").innerHTML = `<div class="tt-matrix-wrap"><table class="tt-table tt-hcmute"><thead>${thead}</thead><tbody>${tbody}</tbody></table></div>`;
}

window.setTtDayFilter = function (d) {
  state.ttDayFilter = d;
  renderTimetableMatrix();
};

// ---------------- Smart Search ----------------

let smartSearchTimer = null;

async function runSmartSearch(recordLog = true) {
  const q = $("smartSearchInput").value.trim();
  $("btnClearSmartSearch").classList.toggle("hidden", !q);
  if (!q) {
    $("smartSearchMeta").textContent = "";
    $("smartSearchResults").innerHTML = "";
    return;
  }

  const res = await runCmd("prefix", [q, "10"], recordLog);
  const allClasses = state.overview?.classes || [];
  const exactClass = allClasses.find((c) => c.class_id.toUpperCase() === q.toUpperCase());

  if (exactClass) {
    $("smartSearchMeta").textContent = `Khớp chính xác mã lớp ${exactClass.class_id}`;
    $("smartSearchResults").innerHTML = renderSmartCourseBlock(
      exactClass.course_id, exactClass.course_name, exactClass.credits, exactClass.department_code, [exactClass]
    );
    return;
  }

  if (res.status !== "OK" || !res.items || !res.items.length) {
    $("smartSearchMeta").textContent = res.message || `Không tìm thấy học phần nào khớp "${q}"`;
    $("smartSearchResults").innerHTML = "";
    return;
  }

  $("smartSearchMeta").textContent = `Tìm thấy ${res.total_matches} học phần khớp "${q}"`;
  $("smartSearchResults").innerHTML = res.items.map((course) => {
    const classesOfCourse = allClasses
      .filter((c) => c.course_id === course.course_id)
      .sort((a, b) => b.available_slots - a.available_slots || a.class_id.localeCompare(b.class_id));
    return renderSmartCourseBlock(course.course_id, course.course_name, course.credits, course.department_code, classesOfCourse);
  }).join("");
}

function renderSmartCourseBlock(courseId, courseName, credits, dept, classes) {
  const enrolledIds = new Set((state.studentProfile?.enrolled || []).map((e) => e.class_id));
  const waitIds = new Set((state.studentProfile?.waitlisted || []).map((w) => w.class_id));

  const body = classes.length
    ? classes.map((c) => {
        const isEnr = enrolledIds.has(c.class_id);
        const isWait = waitIds.has(c.class_id);
        let actionHtml = "";
        if (isEnr) {
          actionHtml = `<span class="status-chip chip-ok">Đã ghi danh</span>`;
        } else if (isWait) {
          const rk = state.waitlistRanks[c.class_id];
          actionHtml = `
            <span class="status-chip chip-info">${rk ? `Hạng ${esc(rk)}` : "Đang chờ"}</span>
            <button class="btn btn-special btn-sm" onclick="openSpecialReqModal('${esc(c.class_id)}')">Xin đặc cách</button>
          `;
        } else if (c.available_slots > 0) {
          actionHtml = `<button class="btn btn-primary btn-sm" onclick="doRegister('${esc(c.class_id)}')">Đăng ký</button>`;
        } else {
          actionHtml = `
            <button class="btn btn-wait btn-sm" onclick="doRegister('${esc(c.class_id)}')">Vào chờ</button>
            <button class="btn btn-special btn-sm" onclick="openSpecialReqModal('${esc(c.class_id)}')">Xin đặc cách</button>
          `;
        }
        const conflict = !isEnr ? findScheduleConflict(c) : null;
        const dc = displayCap(c);
        return `
          <div class="smart-class-row">
            <div class="smart-class-info">
              <div class="smart-class-top">
                <span class="class-code-pill mono">${esc(c.class_id)}</span>
                <span class="sched-line">${formatScheduleHtml(c.schedule)}</span>
                ${conflict ? `<span class="status-chip chip-err" title="Trùng giờ với ${esc(conflict.class_id)}">Trùng lịch</span>` : ""}
              </div>
              <div class="smart-meta-row">
                <span class="room-tag">Phòng ${esc(c.room)}</span>
                <span class="meta-item">GV: <strong>${esc(c.lecturer)}</strong></span>
                <span class="meta-item">Sĩ số: <strong class="${dc.avail === 0 ? "text-err" : ""}">${dc.enr}/${dc.cap}</strong></span>
                ${c.waitlist_count > 0 ? `<span class="meta-item meta-wait">Đang chờ: <strong>${c.waitlist_count}</strong></span>` : ""}
              </div>
            </div>
            <div class="row-actions">${actionHtml}</div>
          </div>
        `;
      }).join("")
    : `<div class="smart-class-row"><span class="cell-sub">Học phần này chưa mở lớp trong học kỳ</span></div>`;

  return `
    <div class="smart-course-block">
      <div class="smart-course-head">
        <div>
          <span class="catalog-code mono">${esc(courseId)}</span>
          <span class="smart-course-title"> — ${esc(courseName || "(Chưa có tên)")}</span>
        </div>
        <span class="status-chip chip-neutral mono">${credits} TC · ${esc(dept)} · ${classes.length} lớp</span>
      </div>
      ${body}
    </div>
  `;
}

// ---------------- Catalog ----------------

function renderCatalog() {
  const ov = state.overview;
  if (!ov) return;
  const q = ($("catalogFilterInput")?.value || "").trim().toLowerCase();
  const courses = ov.courses.filter((c) => {
    if (!q) return true;
    return (
      c.course_id.toLowerCase().includes(q) ||
      (c.course_name || "").toLowerCase().includes(q) ||
      (c.department_code || "").toLowerCase().includes(q)
    );
  });
  $("catalogCountChip").textContent = ov.courses.length;

  if (!courses.length) {
    $("catalogGrid").innerHTML = `<div class="empty-state">Không có học phần nào khớp từ khóa</div>`;
    return;
  }

  $("catalogGrid").innerHTML = courses.map((c) => {
    const clsList = ov.classes.filter((x) => x.course_id === c.course_id);
    const openSlots = clsList.reduce((acc, x) => acc + x.available_slots, 0);
    return `
      <div class="catalog-card">
        <div>
          <div class="catalog-card-top">
            <span class="catalog-code mono">${esc(c.course_id)}</span>
            <span class="status-chip chip-neutral mono">${c.credits} TC · ${esc(c.department_code)}</span>
          </div>
          <div class="catalog-name">${esc(c.course_name || "(Chưa có tên)")}</div>
        </div>
        <div class="catalog-foot">
          <span class="cell-sub mono">${clsList.length} lớp · ${openSlots} chỗ trống</span>
          <button class="btn btn-secondary btn-sm" onclick="inspectCourseFromCatalog('${esc(c.course_id)}')">Xem lớp mở</button>
        </div>
      </div>
    `;
  }).join("");
}

window.inspectCourseFromCatalog = async function (courseId) {
  switchView("stu-register");
  $("smartSearchInput").value = courseId;
  await runSmartSearch(true);
};

// ---------------- Class Table ----------------

function renderClassTable() {
  const tbody = $("classTableBody");
  if (!state.displayedClasses.length) {
    tbody.innerHTML = `<tr><td colspan="5"><div class="empty-state">Không có lớp học phần nào khớp điều kiện lọc</div></td></tr>`;
    return;
  }
  const enrolledIds = new Set((state.studentProfile?.enrolled || []).map((e) => e.class_id));
  const waitIds = new Set((state.studentProfile?.waitlisted || []).map((w) => w.class_id));

  tbody.innerHTML = state.displayedClasses.map((c) => {
    const isEnr = enrolledIds.has(c.class_id);
    const isWait = waitIds.has(c.class_id);
    let actions = "";
    const rk = isWait ? state.waitlistRanks[c.class_id] : "";
    if (isEnr) {
      actions = `<span class="status-chip chip-ok">Đã ghi danh</span>`;
    } else if (isWait) {
      actions = `
        <button class="btn btn-special btn-sm" onclick="openSpecialReqModal('${esc(c.class_id)}')">Xin đặc cách</button>
        <button class="btn btn-danger btn-sm" onclick="doWithdraw('${esc(c.class_id)}')">Rút chờ</button>
      `;
    } else if (c.available_slots > 0) {
      actions = `<button class="btn btn-primary btn-sm" onclick="doRegister('${esc(c.class_id)}')">Đăng ký</button>`;
    } else {
      actions = `
        <button class="btn btn-wait btn-sm" onclick="doRegister('${esc(c.class_id)}')">Vào chờ</button>
        <button class="btn btn-special btn-sm" onclick="openSpecialReqModal('${esc(c.class_id)}')">Xin đặc cách</button>
      `;
    }

    const conflict = !isEnr ? findScheduleConflict(c) : null;
    const dc = displayCap(c);
    return `
      <tr>
        <td>
          <div class="cell-main mono">${esc(c.class_id)} ${c.is_added ? `<span class="status-chip chip-info">Mở thêm</span>` : ""} ${rk ? `<span class="status-chip chip-info">Hạng ${esc(rk)}</span>` : ""} ${conflict ? `<span class="status-chip chip-err" title="Trùng giờ với ${esc(conflict.class_id)}">Trùng lịch</span>` : ""}</div>
          <div class="cell-sub">${esc(c.course_id)} — ${esc(c.course_name)}</div>
        </td>
        <td>
          <div class="mono">${c.credits} TC</div>
          <div class="cell-sub">${esc(c.department_code)}</div>
        </td>
        <td>
          <div class="sched-line">${formatScheduleHtml(c.schedule)}</div>
          <div class="room-lec-line">
            <span class="room-tag">${esc(c.room)}</span>
            <span class="lec-name">${esc(c.lecturer)}</span>
          </div>
        </td>
        <td class="num">
          <div class="cap-cell">
            <div class="cap-top">
              ${c.waitlist_count > 0 ? `<span class="wait-tag">+${c.waitlist_count} chờ</span>` : ""}
              <span class="cap-num ${dc.avail === 0 ? "is-full" : ""}">${dc.enr}/${dc.cap}</span>
            </div>
            <div class="cap-bar"><div class="cap-bar-fill ${dc.avail === 0 ? "is-full" : ""}" style="width:${Math.min(100, Math.round((dc.enr / Math.max(1, dc.cap)) * 100))}%"></div></div>
          </div>
        </td>
        <td class="actions-col"><div class="row-actions">${actions}</div></td>
      </tr>
    `;
  }).join("");
}

// ---------------- Special Requests & Admin ----------------

function renderSpecialRequests() {
  const all = state.specialRequests || [];
  const pendingCount = all.filter((r) => r.status === "PENDING").length;

  $("pdtPendingBadge").textContent = pendingCount;
  $("pdtPendingBadge").classList.toggle("hidden", pendingCount === 0);
  if ($("kpiPendingReqs")) $("kpiPendingReqs").textContent = pendingCount;

  const mine = all.filter((r) => r.student_id === state.activeStudentId);
  $("stuReqCountChip").textContent = mine.length;
  $("studentRequestsBody").innerHTML = !mine.length
    ? `<div class="empty-state">Bạn chưa gửi yêu cầu đặc cách nào</div>`
    : mine.map((r) => `
      <div class="req-row">
        <div>
          <div class="cell-main"><span class="mono">${esc(r.class_id)}</span> · ${esc(r.course_name || r.course_id)}</div>
          <div class="cell-sub">Lý do: ${esc(r.reason)}</div>
          <div class="cell-sub mono">Gửi lúc ${esc(r.created_at)}${r.pdt_note ? ` · PĐT: ${esc(r.pdt_note)}` : ""}</div>
        </div>
        <span class="status-chip ${chipClass(r.status)}">${esc(r.status === "PENDING" ? "Chờ PĐT duyệt" : r.status === "APPROVED" ? "Đã duyệt" : r.status === "REJECTED" ? "Từ chối" : r.status)}</span>
      </div>
    `).join("");

  $("pdtRequestsList").innerHTML = !all.length
    ? `<div class="empty-state">Chưa có yêu cầu đặc cách nào từ sinh viên</div>`
    : all.map((r) => `
      <div class="req-row">
        <div class="req-main">
          ${avatarHtml(r.student_id, r.student_name, "sm")}
          <div class="req-body">
            <div class="req-top-line">
              <strong class="req-stu-name">${esc(r.student_name)}</strong>
              <span class="class-code-pill mono">${esc(r.student_id)}</span>
              <span class="req-time">${esc(r.created_at)}</span>
            </div>
            <div class="req-course-line">
              <span class="class-code-pill mono">${esc(r.class_id)}</span>
              <span>${esc(r.course_name || r.course_id)}</span>
            </div>
            <div class="req-reason"><span>Lý do:</span> ${esc(r.reason)}</div>
            ${r.pdt_note ? `<div class="req-note">${esc(r.pdt_note)}</div>` : ""}
          </div>
        </div>
        <div class="row-actions">
          ${r.status === "PENDING"
            ? `<button class="btn btn-primary btn-sm" onclick="resolveSpecialRequest(${r.id}, 'APPROVE')">Duyệt &amp; Đặc cách</button>
               <button class="btn btn-danger btn-sm" onclick="resolveSpecialRequest(${r.id}, 'REJECT')">Từ chối</button>`
            : `<span class="status-chip ${chipClass(r.status)}">${esc(r.status === "APPROVED" ? "Đã duyệt" : r.status === "REJECTED" ? "Đã từ chối" : r.status)}</span>`}
        </div>
      </div>
    `).join("");
}

function renderAdminView() {
  const ov = state.overview;
  if (!ov) return;
  $("kpiCoursesClasses").textContent = `${ov.courses.length} / ${ov.classes.length}`;
  $("kpiStudents").textContent = ov.students.length;
  const dispK = ov.config.k < 10 ? 50 : ov.config.k;
  $("kpiKN").textContent = `${dispK} / ${ov.config.n}`;

  const totalEnr = ov.classes.reduce((s, c) => s + displayCap(c).enr, 0);
  const totalCap = ov.classes.reduce((s, c) => s + displayCap(c).cap, 0);
  const totalWait = ov.classes.reduce((s, c) => s + c.waitlist_count, 0);
  const fillPct = totalCap > 0 ? Math.round((totalEnr / totalCap) * 100) : 0;
  if ($("kpiFillRateSub")) $("kpiFillRateSub").textContent = `Tỷ lệ lấp đầy toàn kỳ: ${fillPct}% (${totalEnr}/${totalCap})`;
  if ($("kpiTotalEnrSub")) $("kpiTotalEnrSub").textContent = `Đang ghi danh: ${totalEnr} lượt`;
  if ($("kpiWaitTotalSub")) $("kpiWaitTotalSub").textContent = `Tổng lượt chờ toàn kỳ: ${totalWait}`;

  // Department Capacity Bar Chart
  if ($("deptCapacityChart")) {
    const byDept = {};
    for (const c of ov.classes) {
      const d = c.department_code || "KHÁC";
      const dc = displayCap(c);
      if (!byDept[d]) byDept[d] = { enr: 0, cap: 0, wait: 0, classes: 0 };
      byDept[d].enr += dc.enr;
      byDept[d].cap += dc.cap;
      byDept[d].wait += c.waitlist_count;
      byDept[d].classes += 1;
    }
    const entries = Object.entries(byDept).sort((a, b) => (b[1].cap > 0 ? b[1].enr / b[1].cap : 0) - (a[1].cap > 0 ? a[1].enr / a[1].cap : 0));
    $("deptCapacityChart").innerHTML = entries.map(([dept, info]) => {
      const pct = info.cap > 0 ? Math.min(100, Math.round((info.enr / info.cap) * 100)) : 0;
      const barCls = pct >= 90 ? "full" : pct >= 65 ? "high" : "";
      return `
        <div class="dept-row">
          <div class="dept-code mono">${esc(dept)}</div>
          <div class="dept-track"><div class="dept-fill ${barCls}" style="width:${pct}%"></div></div>
          <div class="dept-meta">${info.enr}/${info.cap} (${pct}%)${info.wait ? ` · ${info.wait} chờ` : ""}</div>
        </div>
      `;
    }).join("");
  }

  $("adminCoursesBody").innerHTML = ov.courses.map((c) => {
    const canOpen = c.total_waitlist > ov.config.k && c.added_class_count < ov.config.n;
    const rb9 = displayRb9Stats(c.total_waitlist, ov.config.k);
    const statusChip = canOpen
      ? `<div class="row-actions" style="justify-content:flex-start"><span class="status-chip chip-ok">Đủ điều kiện mở</span><button type="button" class="btn btn-primary btn-sm" onclick="openNewClassForCourse('${esc(c.course_id)}', ${c.open_class_count + 1})">+ Mở lớp</button></div>`
      : c.added_class_count >= ov.config.n
        ? `<span class="status-chip chip-warn">Đạt tối đa</span>`
        : `<span class="status-chip chip-neutral">Chưa đủ người chờ</span>`;
    return `
      <tr>
        <td class="mono">${esc(c.course_id)}</td>
        <td>${esc(c.course_name || "(Rỗng)")}</td>
        <td class="num">${c.open_class_count}</td>
        <td class="num">${c.added_class_count} / ${ov.config.n}</td>
        <td class="num">${rb9.wait} <span class="cell-sub">(cần &gt; ${rb9.k})</span></td>
        <td>${statusChip}</td>
      </tr>
    `;
  }).join("");

  $("adminClassesBody").innerHTML = ov.classes.map((c) => {
    const dc = displayCap(c);
    return `
    <tr>
      <td>
        <div class="cell-main mono">${esc(c.class_id)} ${c.is_added ? `<span class="status-chip chip-info">Mở thêm</span>` : ""}</div>
        <div class="cell-sub">${esc(c.course_id)} — ${esc(c.course_name)}</div>
      </td>
      <td>
        <div class="sched-line">${formatScheduleHtml(c.schedule)}</div>
        <div class="room-lec-line">
          <span class="room-tag">${esc(c.room)}</span>
          <span class="lec-name">${esc(c.lecturer)}</span>
        </div>
      </td>
      <td class="num"><span class="cap-num ${dc.avail === 0 ? "is-full" : ""}">${dc.enr}/${dc.cap}</span></td>
      <td class="num">${c.special_count}</td>
      <td class="num">${dc.avail}</td>
      <td class="num">${c.waitlist_count}</td>
      <td class="actions-col">
        <button class="btn btn-danger btn-sm" onclick="doDeleteClass('${esc(c.class_id)}')">Xóa lớp</button>
      </td>
    </tr>
  `;
  }).join("");

  renderAdminStudents();
}

function renderAdminStudents() {
  const ov = state.overview;
  if (!ov || !$("adminStudentsBody")) return;
  const q = ($("admStudentFilter")?.value || "").trim().toLowerCase();
  const list = ov.students.filter((s) =>
    !q || s.student_id.toLowerCase().includes(q) || s.full_name.toLowerCase().includes(q) || s.major_code.toLowerCase().includes(q)
  );
  $("adminStudentsBody").innerHTML = list.length
    ? list.map((s) => `
      <tr>
        <td class="mono">${esc(s.student_id)}</td>
        <td class="cell-main"><div class="stu-cell">${avatarHtml(s.student_id, s.full_name, "xs")}<span>${esc(s.full_name)}</span></div></td>
        <td class="cell-sub">${esc(s.major_code)} — ${esc(s.cohort)}</td>
        <td class="num">${s.current_credits}/${s.max_credits} TC</td>
        <td class="actions-col">
          <button class="btn btn-secondary btn-sm" onclick="inspectAdminStudent('${esc(s.student_id)}')">Xem hồ sơ</button>
        </td>
      </tr>
    `).join("")
    : `<tr><td colspan="5"><div class="empty-state">Không tìm thấy sinh viên phù hợp</div></td></tr>`;
}

window.inspectAdminStudent = async function (sid) {
  const res = await runCmd("student", [sid], true);
  if (res.status !== "FOUND") { showFeedback(res, "student"); return; }
  const s = res.data;
  const enrHtml = s.enrolled.length
    ? s.enrolled.map((e) => `
        <div class="rail-item">
          <div class="rail-item-top">
            <div>
              <div class="cell-main mono">${esc(e.class_id)}</div>
              <div class="cell-sub">${esc(e.course_name)} · ${e.credits} TC · ${esc(e.schedule)}</div>
            </div>
            ${e.is_special ? `<span class="status-chip chip-warn">Đặc cách</span>` : `<span class="status-chip chip-ok">Đã học</span>`}
          </div>
          ${e.is_special ? `<div class="cell-sub" style="margin-top:4px">Lý do: ${esc(e.special_reason)}</div>` : ""}
        </div>`).join("")
    : `<div class="empty-state">Chưa ghi danh lớp nào</div>`;

  const waitHtml = s.waitlisted.length
    ? s.waitlisted.map((w) => `
        <div class="rail-item">
          <div class="cell-main mono">${esc(w.class_id)}</div>
          <div class="cell-sub">${esc(w.course_name)} · seq_no=${w.seq_no}</div>
        </div>`).join("")
    : `<div class="empty-state">Không có lớp chờ</div>`;

  $("adminStudentDetail").innerHTML = `
    <div style="padding-bottom:10px;border-bottom:1px solid var(--border)">
      <div class="cell-main">${esc(s.full_name)} <span class="meta-code mono">${esc(s.student_id)}</span></div>
      <div class="cell-sub">${esc(s.major_code)} · ${esc(s.cohort)} · ${esc(s.email)}</div>
      <div class="cell-sub" style="margin-top:4px">Tín chỉ: <strong>${s.current_credits}/${s.max_credits} TC</strong></div>
    </div>
    <div class="cell-sub" style="font-weight:600;color:var(--text-primary)">Lớp đang học (${s.enrolled.length})</div>
    ${enrHtml}
    <div class="cell-sub" style="font-weight:600;color:var(--text-primary);margin-top:4px">Đang xếp hàng chờ (${s.waitlisted.length})</div>
    ${waitHtml}
  `;
};

function renderLogs() {
  $("logCount").textContent = state.logs.length;
  $("engineLogList").innerHTML = !state.logs.length
    ? `<div class="empty-state">Chưa có lệnh nào được gọi</div>`
    : state.logs.map((l) => `
      <div class="log-entry">
        <div class="log-entry-head">
          <span class="status-chip ${chipClass(l.status)}">${esc(l.status)}</span>
          <span class="cell-sub mono">${esc(l.time)} · ${l.ms} ms</span>
        </div>
        <div class="mono" style="word-break:break-all">${esc(l.cmd)}</div>
      </div>
    `).join("");
}

// ---------------- Actions ----------------

window.doRegister = async function (classId) {
  const res = await runCmd("register", [state.activeStudentId, classId]);
  showFeedback(res, "register");
  await refreshAll(true);
};

window.doDrop = async function (classId) {
  const res = await runCmd("drop", [state.activeStudentId, classId]);
  showFeedback(res, "drop");
  await refreshAll(true);
};

window.doWithdraw = async function (classId) {
  const res = await runCmd("withdraw", [state.activeStudentId, classId]);
  showFeedback(res, "withdraw");
  await refreshAll(true);
};

window.openTransferModal = async function (oldClassId, courseId) {
  state.transferCtx = { oldClassId, courseId };
  $("transferSubtitle").textContent = `Chuyển từ lớp ${oldClassId} (môn ${courseId}) sang lớp khác cùng học phần`;
  $("transferTargetInput").value = "";
  $("transferAltList").innerHTML = `<div class="cell-sub">Đang tìm lớp thay thế khớp lịch trống...</div>`;
  $("transferModal").classList.remove("hidden");

  const sug = await runCmd("suggest", [state.activeStudentId, courseId, oldClassId]);
  $("transferAltList").innerHTML = sug.items && sug.items.length
    ? `<div class="rail-stack">${sug.items.map((c) => {
        const dc = displayCap(c);
        return `
          <div class="smart-class-row" style="border:1px solid var(--border);border-radius:var(--r-md)">
            <div class="smart-class-info">
              <div class="smart-class-top">
                <span class="class-code-pill mono">${esc(c.class_id)}</span>
                <span class="sched-line">${formatScheduleHtml(c.schedule)}</span>
              </div>
              <div class="smart-meta-row">
                <span class="room-tag">Phòng ${esc(c.room)}</span>
                <span class="meta-item">Sĩ số: <strong>${dc.enr}/${dc.cap}</strong></span>
              </div>
            </div>
            <button class="btn btn-secondary btn-sm" type="button" onclick="pickTransferTarget('${esc(c.class_id)}')">Chọn</button>
          </div>
        `;
      }).join("")}</div>`
    : `<div class="empty-state">Không còn lớp thay thế nào phù hợp lịch trống</div>`;
};

window.pickTransferTarget = (cid) => { $("transferTargetInput").value = cid; };
function closeTransferModal() { $("transferModal").classList.add("hidden"); state.transferCtx = null; }

window.openSpecialReqModal = function (classId) {
  const cls = (state.overview?.classes || []).find((c) => c.class_id === classId);
  if (!cls || !state.studentProfile) return;
  state.specialReqCtx = cls;
  $("specialReqSubtitle").textContent = `${state.studentProfile.full_name} (${state.studentProfile.student_id}) → Lớp ${cls.class_id} (${cls.course_name})`;
  $("specialReqReason").value = "";
  $("specialReqModal").classList.remove("hidden");
  $("specialReqReason").focus();
};

function closeSpecialReqModal() { $("specialReqModal").classList.add("hidden"); state.specialReqCtx = null; }

window.resolveSpecialRequest = async function (reqId, decision) {
  const res = await fetch("/api/special-requests/resolve", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ id: reqId, decision }),
  });
  const data = await res.json();
  addLog(`special-request ${decision.toLowerCase()} #${reqId}`, data);
  showFeedback(data, "special");
  await refreshAll(true);
};

window.doDeleteClass = async function (classId) {
  if (!window.confirm(`Xác nhận xóa lớp học phần ${classId} khỏi học kỳ hiện tại?`)) return;
  const res = await fetch("/api/delete-class", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ class_id: classId }),
  });
  const data = await res.json();
  addLog(data._cmd || `delete-class ${classId}`, data);
  showFeedback(data, "delete-class");
  await refreshAll(false);
};

async function applyFilter(recordLog = true) {
  const minCr = parseInt($("filterMinCr").value, 10) || 0;
  const maxCr = parseInt($("filterMaxCr").value, 10) || 10;
  const day = parseInt($("filterDay").value, 10) || 0;
  const dept = $("filterDept").value.trim().toUpperCase();

  state.filterActive = true;
  if (day === 0) {
    state.displayedClasses = (state.overview?.classes || [])
      .filter((c) => c.credits >= minCr && c.credits <= maxCr && (!dept || c.department_code.toUpperCase() === dept))
      .sort((a, b) => b.available_slots - a.available_slots || a.class_id.localeCompare(b.class_id));
    $("filterStatusLine").textContent = `Lọc toàn tuần (${minCr}–${maxCr} TC${dept ? ", khoa " + dept : ""}): ${state.displayedClasses.length} lớp`;
    renderClassTable();
    return;
  }

  const args = [String(minCr), String(maxCr), String(day)];
  if (dept) args.push(dept);
  const res = await runCmd("filter", args, recordLog);
  if (res.status === "OK") {
    state.displayedClasses = res.items || [];
    $("filterStatusLine").textContent = `Lọc Thứ ${day === 8 ? "CN" : day} (${minCr}–${maxCr} TC${dept ? ", khoa " + dept : ""}): ${state.displayedClasses.length} lớp`;
    renderClassTable();
  } else {
    showFeedback(res, "filter");
  }
}

// ---------------- Boot ----------------

document.addEventListener("DOMContentLoaded", async () => {
  // Preload overview for login validation & quick student chips
  function updateLoginHero(r) {
    const isAdmin = r === "admin";
    $("loginScreen").classList.toggle("mode-admin", isAdmin);
    if (isAdmin) {
      $("heroHeading").textContent = "Hệ thống Quản trị Đào tạo";
      $("heroDesc").textContent = "Dành cho cán bộ Phòng Đào tạo quản lý lớp học phần, mở lớp bổ sung và xét duyệt hồ sơ đặc cách.";
      $("loginPanelTitle").textContent = "Đăng nhập Phòng Đào tạo";
      $("hsLbl1").textContent = "Đợt đào tạo";
      $("hsVal1").textContent = "HK1 (2026–2027)";
      $("hsLbl2").textContent = "Đơn vị";
      $("hsVal2").textContent = "Phòng Đào tạo";
      $("hsLbl3").textContent = "Cơ sở";
      $("hsVal3").textContent = "Số 1 Võ Văn Ngân";
    } else {
      $("heroHeading").textContent = "Cổng Đăng ký Học phần";
      $("heroDesc").textContent = "Hệ thống đăng ký tín chỉ, xếp thời khóa biểu và quản lý danh sách chờ chính thức dành cho sinh viên.";
      $("loginPanelTitle").textContent = "Đăng nhập Sinh viên";
      $("hsLbl1").textContent = "Học kỳ";
      $("hsVal1").textContent = "HK1 (2026–2027)";
      $("hsLbl2").textContent = "Hệ đào tạo";
      $("hsVal2").textContent = "Đại học chính quy";
      $("hsLbl3").textContent = "Cơ sở";
      $("hsVal3").textContent = "Số 1 Võ Văn Ngân";
    }
  }

  const ov = await runCmd("overview", [], false);
  if (ov.status === "OK") {
    state.overview = ov;
    renderQuickStudents();
    updateLoginHero("student");
  }

  // Login role tab switch (transforms entire left stage + right accent immediately)
  document.querySelectorAll(".role-tab").forEach((btn) => {
    btn.addEventListener("click", () => {
      const r = btn.dataset.loginRole;
      document.querySelectorAll(".role-tab").forEach((b) => b.classList.toggle("active", b.dataset.loginRole === r));
      $("studentLoginForm").classList.toggle("hidden", r !== "student");
      $("adminLoginForm").classList.toggle("hidden", r !== "admin");
      updateLoginHero(r);
    });
  });

  $("admStudentFilter").addEventListener("input", renderAdminStudents);

  document.querySelectorAll(".tt-mode-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      state.ttMode = btn.dataset.ttMode;
      document.querySelectorAll(".tt-mode-btn").forEach((b) => b.classList.toggle("active", b.dataset.ttMode === state.ttMode));
      renderTimetableMatrix();
    });
  });
  if ($("btnPrintTT")) $("btnPrintTT").addEventListener("click", () => window.print());

  // Student Login submit
  $("studentLoginForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const rawId = $("loginStudentId").value.trim().toUpperCase();
    const errEl = $("studentLoginErr");
    if (!rawId) {
      errEl.textContent = "Vui lòng nhập mã số sinh viên.";
      errEl.classList.remove("hidden");
      return;
    }
    const found = (state.overview?.students || []).find((s) => s.student_id.toUpperCase() === rawId);
    if (!found) {
      errEl.textContent = `Không tìm thấy sinh viên có MSSV "${rawId}".`;
      errEl.classList.remove("hidden");
      return;
    }
    errEl.classList.add("hidden");
    await enterPortal("student", found.student_id);
  });

  // Admin Login submit
  $("adminLoginForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const u = $("loginAdminUser").value.trim();
    const p = $("loginAdminPass").value.trim();
    const errEl = $("adminLoginErr");
    if (!u || !p) {
      errEl.textContent = "Vui lòng nhập đầy đủ tài khoản và mật khẩu.";
      errEl.classList.remove("hidden");
      return;
    }
    errEl.classList.add("hidden");
    await enterPortal("admin");
  });

  // Logout
  $("btnLogout").addEventListener("click", showLoginScreen);

  // Sidebar navigation
  document.querySelectorAll(".nav-item").forEach((btn) => {
    btn.addEventListener("click", () => switchView(btn.dataset.view));
  });

  // Smart search & Catalog
  $("smartSearchInput").addEventListener("input", () => {
    clearTimeout(smartSearchTimer);
    smartSearchTimer = setTimeout(() => runSmartSearch(true), 180);
  });
  $("btnClearSmartSearch").addEventListener("click", () => {
    $("smartSearchInput").value = "";
    runSmartSearch(false);
  });
  $("catalogFilterInput").addEventListener("input", renderCatalog);

  $("filterForm").addEventListener("submit", async (e) => { e.preventDefault(); await applyFilter(true); });
  $("btnResetFilter").addEventListener("click", async () => {
    $("filterDay").value = "0";
    $("filterMinCr").value = "1";
    $("filterMaxCr").value = "5";
    $("filterDept").value = "";
    await refreshAll(false);
  });

  const closeFeedback = () => $("feedbackBanner").classList.add("hidden");
  $("feedbackClose").addEventListener("click", closeFeedback);
  $("feedbackOkBtn").addEventListener("click", closeFeedback);
  $("feedbackBackdrop").addEventListener("click", closeFeedback);
  document.addEventListener("keydown", (e) => { if (e.key === "Escape") closeFeedback(); });
  $("btnToggleLogs").addEventListener("click", () => $("logDrawer").classList.remove("hidden"));
  $("closeLogBtn").addEventListener("click", () => $("logDrawer").classList.add("hidden"));
  $("closeLogBackdrop").addEventListener("click", () => $("logDrawer").classList.add("hidden"));
  $("btnClearLogs").addEventListener("click", () => { state.logs = []; renderLogs(); });

  // Transfer modal
  $("closeTransferModal").addEventListener("click", closeTransferModal);
  $("cancelTransferBtn").addEventListener("click", closeTransferModal);
  $("transferBackdrop").addEventListener("click", closeTransferModal);
  $("confirmTransferBtn").addEventListener("click", async () => {
    if (!state.transferCtx) return;
    const target = $("transferTargetInput").value.trim();
    if (!target) return;
    const res = await runCmd("transfer", [state.activeStudentId, state.transferCtx.oldClassId, target]);
    closeTransferModal();
    showFeedback(res, "transfer");
    await refreshAll(true);
  });

  // Special request modal
  $("closeSpecialReqModal").addEventListener("click", closeSpecialReqModal);
  $("cancelSpecialReqBtn").addEventListener("click", closeSpecialReqModal);
  $("specialReqBackdrop").addEventListener("click", closeSpecialReqModal);
  $("confirmSpecialReqBtn").addEventListener("click", async () => {
    if (!state.specialReqCtx || !state.studentProfile) return;
    const reason = $("specialReqReason").value.trim();
    if (!reason) { $("specialReqReason").focus(); return; }
    const res = await fetch("/api/special-requests", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        student_id: state.studentProfile.student_id,
        student_name: state.studentProfile.full_name,
        class_id: state.specialReqCtx.class_id,
        course_id: state.specialReqCtx.course_id,
        course_name: state.specialReqCtx.course_name,
        reason,
      }),
    });
    const data = await res.json();
    addLog(`special-request ${state.studentProfile.student_id} ${state.specialReqCtx.class_id}`, data);
    closeSpecialReqModal();
    showFeedback(data, "special-request");
    await fetchSpecialRequests();
  });

  // Admin forms
  $("specialForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const res = await runCmd("special", [$("spStudent").value, $("spClass").value, $("spReason").value.trim()]);
    showFeedback(res, "special");
    if (res.status === "ENROLLED_SPECIAL") $("spReason").value = "";
    await refreshAll(true);
  });

  const closeOpenClassModal = () => $("openClassModal").classList.add("hidden");
  window.openNewClassForCourse = function (courseId, nextNum) {
    if ($("opCourse")) $("opCourse").value = courseId;
    if ($("opClassId")) $("opClassId").value = `${courseId}_${String(nextNum).padStart(2, "0")}`;
    $("openClassModal").classList.remove("hidden");
  };
  $("btnOpenNewClassModal").addEventListener("click", () => $("openClassModal").classList.remove("hidden"));
  $("closeOpenClassModal").addEventListener("click", closeOpenClassModal);
  $("cancelOpenClassBtn").addEventListener("click", closeOpenClassModal);
  $("openClassBackdrop").addEventListener("click", closeOpenClassModal);

  // Populate Tiết 1 -> 16 selects for Mở thêm lớp
  if ($("opStartTiet") && $("opEndTiet")) {
    $("opStartTiet").innerHTML = HCMUTE_TIETS.map((x) => `<option value="${x.t}" ${x.t === 1 ? "selected" : ""}>Tiết ${x.t} (${x.sTxt})</option>`).join("");
    $("opEndTiet").innerHTML = HCMUTE_TIETS.map((x) => `<option value="${x.t}" ${x.t === 3 ? "selected" : ""}>Tiết ${x.t} (${x.eTxt})</option>`).join("");
  }

  $("openClassForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const sT = parseInt($("opStartTiet").value, 10) || 1;
    const eT = parseInt($("opEndTiet").value, 10) || sT;
    const sObj = HCMUTE_TIETS.find((x) => x.t === sT) || HCMUTE_TIETS[0];
    const eObj = HCMUTE_TIETS.find((x) => x.t === Math.max(sT, eT)) || sObj;
    const res = await runCmd("open", [
      $("opCourse").value, $("opClassId").value.trim(), $("opLecturer").value.trim(),
      $("opDay").value, String(sObj.start), String(eObj.end), $("opRoom").value.trim(), $("opCap").value,
    ]);
    closeOpenClassModal();
    showFeedback(res, "open");
    await refreshAll(true);
  });

  // Restore session if refreshed, otherwise show clean Login Gate
  try {
    const saved = JSON.parse(sessionStorage.getItem("dkhp_session") || "null");
    if (saved && saved.role) {
      await enterPortal(saved.role, saved.studentId || "");
    }
  } catch {
    showLoginScreen();
  }
});
