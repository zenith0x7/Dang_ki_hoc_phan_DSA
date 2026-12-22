#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "core/Registry.h"
#include "persistence/CsvStore.h"

namespace {

std::string nowTimestamp() {
    std::time_t tt = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &tt);
#else
    localtime_r(&tt, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

// Tach dong lenh theo dau cach, giu nguyen cum trong ngoac kep "...".
std::vector<std::string> splitCommand(const std::string& line) {
    std::vector<std::string> args;
    std::string cur;
    bool inQuote = false, active = false;
    for (char c : line) {
        if (inQuote) {
            if (c == '"') inQuote = false;
            else cur.push_back(c);
        } else if (c == '"') {
            inQuote = true;
            active = true;
        } else if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (active) { args.push_back(cur); cur.clear(); active = false; }
        } else {
            cur.push_back(c);
            active = true;
        }
    }
    if (active) args.push_back(cur);
    return args;
}

bool parseInt(const std::string& s, int& out) {
    try {
        std::size_t pos = 0;
        out = std::stoi(s, &pos);
        return pos == s.size();
    } catch (...) {
        return false;
    }
}

// ---------------- JSON helpers (chi dung khi chay voi co --json cho Web UI) ----------------

std::string jsonStr(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20) out += " ";
        else out.push_back(static_cast<char>(c));
    }
    out.push_back('"');
    return out;
}

std::string classViewJson(const core::ClassView& v) {
    std::ostringstream o;
    o << "{"
      << "\"class_id\":" << jsonStr(v.class_id)
      << ",\"course_id\":" << jsonStr(v.course_id)
      << ",\"course_name\":" << jsonStr(v.course_name)
      << ",\"credits\":" << v.credits
      << ",\"department_code\":" << jsonStr(v.department_code)
      << ",\"lecturer\":" << jsonStr(v.lecturer)
      << ",\"day\":" << v.schedule.day
      << ",\"start_minute\":" << v.schedule.start_minute
      << ",\"end_minute\":" << v.schedule.end_minute
      << ",\"schedule\":" << jsonStr(v.schedule.format())
      << ",\"room\":" << jsonStr(v.room)
      << ",\"max_capacity\":" << v.max_capacity
      << ",\"enrolled_count\":" << v.enrolled_count
      << ",\"special_count\":" << v.special_count
      << ",\"is_added\":" << (v.is_added ? "true" : "false")
      << ",\"available_slots\":" << v.available_slots
      << ",\"waitlist_count\":" << v.waitlist_count
      << "}";
    return o.str();
}

std::string classListJson(const std::vector<core::ClassView>& items) {
    std::ostringstream o;
    o << "[";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) o << ",";
        o << classViewJson(items[i]);
    }
    o << "]";
    return o.str();
}

std::string studentViewJson(const core::StudentView& s) {
    std::ostringstream o;
    o << "{"
      << "\"student_id\":" << jsonStr(s.student_id)
      << ",\"full_name\":" << jsonStr(s.full_name)
      << ",\"email\":" << jsonStr(s.email)
      << ",\"major_code\":" << jsonStr(s.major_code)
      << ",\"cohort\":" << jsonStr(s.cohort)
      << ",\"current_credits\":" << s.current_credits
      << ",\"max_credits\":" << s.max_credits
      << ",\"enrolled\":[";
    for (std::size_t i = 0; i < s.enrolled.size(); ++i) {
        if (i > 0) o << ",";
        const auto& e = s.enrolled[i];
        o << "{\"class_id\":" << jsonStr(e.class_id)
          << ",\"course_id\":" << jsonStr(e.course_id)
          << ",\"course_name\":" << jsonStr(e.course_name)
          << ",\"credits\":" << e.credits
          << ",\"day\":" << e.schedule.day
          << ",\"start_minute\":" << e.schedule.start_minute
          << ",\"end_minute\":" << e.schedule.end_minute
          << ",\"schedule\":" << jsonStr(e.schedule.format())
          << ",\"is_special\":" << (e.is_special ? "true" : "false")
          << ",\"special_reason\":" << jsonStr(e.special_reason) << "}";
    }
    o << "],\"waitlisted\":[";
    for (std::size_t i = 0; i < s.waitlisted.size(); ++i) {
        if (i > 0) o << ",";
        const auto& w = s.waitlisted[i];
        o << "{\"class_id\":" << jsonStr(w.class_id)
          << ",\"course_id\":" << jsonStr(w.course_id)
          << ",\"course_name\":" << jsonStr(w.course_name)
          << ",\"seq_no\":" << w.seq_no
          << ",\"timestamp\":" << jsonStr(w.timestamp) << "}";
    }
    o << "]}";
    return o.str();
}

std::string opResultJson(const core::OpResult& r) {
    std::ostringstream o;
    o << "{"
      << "\"status\":" << jsonStr(r.status)
      << ",\"message\":" << jsonStr(r.message)
      << ",\"rank\":" << r.rank
      << ",\"waitlist_total\":" << r.waitlist_total
      << ",\"seq_no\":" << r.seq_no
      << ",\"timestamp\":" << jsonStr(r.timestamp)
      << ",\"conflict_class_id\":" << jsonStr(r.conflict_class_id)
      << ",\"removed_waitlist_class_id\":" << jsonStr(r.removed_waitlist_class_id)
      << ",\"open_class_count\":" << r.open_class_count
      << ",\"promotion\":{\"waitlist_empty\":" << (r.promotion.waitlist_empty ? "true" : "false")
      << ",\"promoted\":[";
    for (std::size_t i = 0; i < r.promotion.promoted.size(); ++i) {
        if (i > 0) o << ",";
        o << "{\"student_id\":" << jsonStr(r.promotion.promoted[i].student_id)
          << ",\"seq_no\":" << r.promotion.promoted[i].seq_no << "}";
    }
    o << "],\"evicted\":[";
    for (std::size_t i = 0; i < r.promotion.evicted.size(); ++i) {
        if (i > 0) o << ",";
        const auto& ev = r.promotion.evicted[i];
        o << "{\"student_id\":" << jsonStr(ev.student_id) << ",\"seq_no\":" << ev.seq_no
          << ",\"reason\":" << jsonStr(ev.reason)
          << ",\"conflict_class_id\":" << jsonStr(ev.conflict_class_id) << "}";
    }
    o << "]},\"suggestions\":" << classListJson(r.suggestions) << "}";
    return o.str();
}

std::string overviewJson(const core::Registry& reg) {
    std::ostringstream o;
    o << "{\"status\":\"OK\""
      << ",\"config\":{\"k\":" << reg.waitlist_threshold_k
      << ",\"n\":" << reg.max_extra_classes_n
      << ",\"next_seq_no\":" << reg.next_seq_no << "}"
      << ",\"students\":[";
    for (std::size_t i = 0; i < reg.students.size(); ++i) {
        if (i > 0) o << ",";
        const auto& s = reg.students[i];
        o << "{\"student_id\":" << jsonStr(s.student_id)
          << ",\"full_name\":" << jsonStr(s.full_name)
          << ",\"major_code\":" << jsonStr(s.major_code)
          << ",\"cohort\":" << jsonStr(s.cohort)
          << ",\"current_credits\":" << s.current_credits
          << ",\"max_credits\":" << s.max_credits << "}";
    }
    o << "],\"courses\":[";
    for (std::size_t i = 0; i < reg.courses.size(); ++i) {
        if (i > 0) o << ",";
        const auto& c = reg.courses[i];
        o << "{\"course_id\":" << jsonStr(c.course_id)
          << ",\"course_name\":" << jsonStr(c.course_name)
          << ",\"credits\":" << c.credits
          << ",\"department_code\":" << jsonStr(c.department_code)
          << ",\"open_class_count\":" << c.open_class_count
          << ",\"added_class_count\":" << core::countAddedClassesForCourse(reg, c)
          << ",\"total_waitlist\":" << c.total_waitlist << "}";
    }
    o << "],\"classes\":[";
    for (int i = 0; i < static_cast<int>(reg.classes.size()); ++i) {
        if (i > 0) o << ",";
        o << classViewJson(core::buildClassView(reg, i));
    }
    o << "]}";
    return o.str();
}

// ---------------- Text CLI printers (che do mac dinh) ----------------

void printClass(const core::ClassView& v) {
    std::cout << "  " << v.class_id << " | " << v.course_id << " (" << v.course_name << ") | "
              << v.credits << " TC | Khoa: " << v.department_code << " | GV: " << v.lecturer
              << " | " << v.schedule.format() << " | Phong: " << v.room << " | Si so: "
              << v.enrolled_count << "/" << v.max_capacity << " (SPECIAL: " << v.special_count
              << ", Trong: " << v.available_slots << ", Cho: " << v.waitlist_count << ")"
              << (v.is_added ? " [MO THEM]" : "") << "\n";
}

void printStudent(const core::StudentView& s) {
    std::cout << "  SV: " << s.student_id << " - " << s.full_name << " | Nganh: " << s.major_code
              << " | Tin chi: " << s.current_credits << "/" << s.max_credits << "\n";
    std::cout << "  ENROLLED (" << s.enrolled.size() << "):\n";
    for (const auto& e : s.enrolled) {
        std::cout << "    - " << e.class_id << " (" << e.course_id << ", " << e.credits << " TC, "
                  << e.schedule.format() << ")";
        if (e.is_special) std::cout << " [SPECIAL: " << e.special_reason << "]";
        std::cout << "\n";
    }
    std::cout << "  WAITLISTED (" << s.waitlisted.size() << "):\n";
    for (const auto& w : s.waitlisted) {
        std::cout << "    - " << w.class_id << " (" << w.course_id << ", seq_no=" << w.seq_no
                  << ", ts=" << w.timestamp << ")\n";
    }
}

void printOp(const core::OpResult& r) {
    std::cout << "[" << r.status << "] " << r.message << "\n";
    if (!r.removed_waitlist_class_id.empty()) {
        std::cout << "  Da go muc cho tai lop: " << r.removed_waitlist_class_id << "\n";
    }
    if (r.status == "CLASS_CREATED") {
        std::cout << "  open_class_count moi: " << r.open_class_count << "\n";
    }
    for (const auto& p : r.promotion.promoted) {
        std::cout << "  + DON LEN: " << p.student_id << " (seq_no=" << p.seq_no << ")\n";
    }
    for (const auto& ev : r.promotion.evicted) {
        std::cout << "  - AUTO-EVICT: " << ev.student_id << " (ly do=" << ev.reason << ")\n";
    }
    if (r.promotion.waitlist_empty) std::cout << "  [WAITLIST_EMPTY]\n";
    if (!r.suggestions.empty()) {
        std::cout << "  Goi y lop thay the (YCDX2):\n";
        for (const auto& cls : r.suggestions) printClass(cls);
    }
}

void help() {
    std::cout
        << "Lenh ho tro (D3 - Tang Presentation):\n"
        << "  class <class_id> | student <student_id>             (MC1)\n"
        << "  filter <min_cr> <max_cr> <day> [dept]               (MC2a)\n"
        << "  register <sv> <lop> | drop <sv> <lop>               (Dang ky / Huy + MC2b)\n"
        << "  transfer <sv> <lop_cu> <lop_moi>                    (YCDX1)\n"
        << "  suggest <sv> <mon> [exclude_lop]                    (YCDX2)\n"
        << "  rank <sv> <lop> | withdraw <sv> <lop>               (YCDX3)\n"
        << "  prefix <\"tien to\"> [K_limit]                        (YCDX4)\n"
        << "  special <sv> <lop> <\"ly do\">                        (YCDX5)\n"
        << "  capacity <lop> <si_so_moi>                          (PDT doi si so)\n"
        << "  open <mon> <lop> <\"GV\"> <day> <start> <end> <room> <cap> (PDT mo lop)\n"
        << "  save [thu_muc] | help | quit\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string dataDir = "data/sample";
    bool jsonMode = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--json") jsonMode = true;
        else dataDir = arg;
    }

    core::Registry reg;
    auto loaded = persistence::loadCsv(reg, dataDir);
    if (!loaded.ok) {
        if (jsonMode) {
            std::cout << "{\"status\":\"ERROR\",\"message\":\"Khong khoi dong duoc tu CSV\"}" << std::endl;
        } else {
            std::cerr << "[ERROR] Khong khoi dong duoc tu '" << dataDir << "':\n";
            for (const auto& e : loaded.errors) std::cerr << "  - " << e << "\n";
        }
        return 1;
    }

    if (jsonMode) {
        std::cout << "{\"status\":\"READY\",\"students\":" << loaded.students_loaded
                  << ",\"courses\":" << loaded.courses_loaded
                  << ",\"classes\":" << loaded.classes_loaded << "}" << std::endl;
    } else {
        std::cout << "Da nap '" << dataDir << "': " << loaded.students_loaded << " SV, "
                  << loaded.courses_loaded << " mon, " << loaded.classes_loaded << " lop, "
                  << loaded.enrollments_loaded << " ghi danh, " << loaded.waitlist_loaded
                  << " cho (next_seq_no=" << reg.next_seq_no << "). Go 'help' de xem lenh.\n";
    }

    std::string line;
    while (std::getline(std::cin, line)) {
        auto a = splitCommand(line);
        if (a.empty() || a[0][0] == '#') continue;
        const std::string& cmd = a[0];

        if (cmd == "quit" || cmd == "exit") break;
        else if (cmd == "overview" && jsonMode) {
            std::cout << overviewJson(reg) << std::endl;
        } else if (cmd == "reload" && jsonMode) {
            auto r = persistence::loadCsv(reg, dataDir);
            std::cout << (r.ok ? overviewJson(reg) : "{\"status\":\"ERROR\",\"message\":\"Loi nap lai CSV\"}")
                      << std::endl;
        } else if (cmd == "help") {
            if (jsonMode) std::cout << "{\"status\":\"OK\"}" << std::endl;
            else help();
        } else if (cmd == "class") {
            auto r = core::findClass(reg, a.size() >= 2 ? a[1] : "");
            if (jsonMode) {
                std::cout << "{\"status\":" << jsonStr(r.status) << ",\"message\":" << jsonStr(r.message);
                if (r.status == "FOUND") std::cout << ",\"data\":" << classViewJson(r.data);
                std::cout << "}" << std::endl;
            } else {
                std::cout << "[" << r.status << "] " << r.message << "\n";
                if (r.status == "FOUND") printClass(r.data);
            }
        } else if (cmd == "student") {
            auto r = core::findStudent(reg, a.size() >= 2 ? a[1] : "");
            if (jsonMode) {
                std::cout << "{\"status\":" << jsonStr(r.status) << ",\"message\":" << jsonStr(r.message);
                if (r.status == "FOUND") std::cout << ",\"data\":" << studentViewJson(r.data);
                std::cout << "}" << std::endl;
            } else {
                std::cout << "[" << r.status << "] " << r.message << "\n";
                if (r.status == "FOUND") printStudent(r.data);
            }
        } else if (cmd == "filter") {
            int mn = -1, mx = -1, day = -1;
            if (a.size() < 4 || !parseInt(a[1], mn) || !parseInt(a[2], mx) || !parseInt(a[3], day)) {
                if (jsonMode) std::cout << "{\"status\":\"INVALID_PARAMETER\",\"message\":\"Tham so sai\",\"items\":[]}" << std::endl;
                else std::cout << "[INVALID_PARAMETER]\n";
                continue;
            }
            auto r = core::filterClasses(reg, mn, mx, day, a.size() >= 5 ? a[4] : "");
            if (jsonMode) {
                std::cout << "{\"status\":" << jsonStr(r.status) << ",\"message\":" << jsonStr(r.message)
                          << ",\"items\":" << classListJson(r.items) << "}" << std::endl;
            } else {
                std::cout << "[" << r.status << "] " << r.items.size() << " lop.\n";
                for (const auto& c : r.items) printClass(c);
            }
        } else if (cmd == "register") {
            auto r = core::registerClass(reg, a.size() >= 2 ? a[1] : "", a.size() >= 3 ? a[2] : "", nowTimestamp());
            if (jsonMode) std::cout << opResultJson(r) << std::endl;
            else printOp(r);
        } else if (cmd == "drop") {
            auto r = core::dropClass(reg, a.size() >= 2 ? a[1] : "", a.size() >= 3 ? a[2] : "", nowTimestamp());
            if (jsonMode) std::cout << opResultJson(r) << std::endl;
            else printOp(r);
        } else if (cmd == "transfer") {
            auto r = core::transferClass(reg, a.size() >= 2 ? a[1] : "", a.size() >= 3 ? a[2] : "",
                                         a.size() >= 4 ? a[3] : "", nowTimestamp());
            if (jsonMode) std::cout << opResultJson(r) << std::endl;
            else printOp(r);
        } else if (cmd == "suggest") {
            auto r = core::suggestAlternatives(reg, a.size() >= 2 ? a[1] : "",
                                               a.size() >= 3 ? a[2] : "", a.size() >= 4 ? a[3] : "");
            if (jsonMode) {
                std::cout << "{\"status\":" << jsonStr(r.status) << ",\"message\":" << jsonStr(r.message)
                          << ",\"items\":" << classListJson(r.items) << "}" << std::endl;
            } else {
                std::cout << "[" << r.status << "] " << r.items.size() << " lop thay the.\n";
                if (!r.message.empty()) std::cout << "  " << r.message << "\n";
                for (const auto& c : r.items) printClass(c);
            }
        } else if (cmd == "rank") {
            auto r = core::waitlistRank(reg, a.size() >= 2 ? a[1] : "", a.size() >= 3 ? a[2] : "");
            if (jsonMode) std::cout << opResultJson(r) << std::endl;
            else printOp(r);
        } else if (cmd == "withdraw") {
            auto r = core::withdrawWaitlist(reg, a.size() >= 2 ? a[1] : "", a.size() >= 3 ? a[2] : "");
            if (jsonMode) std::cout << opResultJson(r) << std::endl;
            else printOp(r);
        } else if (cmd == "prefix") {
            int kLim = 10;
            if (a.size() >= 3 && !parseInt(a[2], kLim)) {
                if (jsonMode) std::cout << "{\"status\":\"INVALID_LIMIT\",\"message\":\"K_limit sai\",\"items\":[]}" << std::endl;
                else std::cout << "[INVALID_LIMIT]\n";
                continue;
            }
            auto r = core::suggestCourses(reg, a.size() >= 2 ? a[1] : "", kLim);
            if (jsonMode) {
                std::ostringstream o;
                o << "{\"status\":" << jsonStr(r.status)
                  << ",\"message\":" << jsonStr(r.message)
                  << ",\"query_normalized\":" << jsonStr(r.query_normalized)
                  << ",\"total_matches\":" << r.total_matches
                  << ",\"returned_count\":" << r.returned_count
                  << ",\"remaining\":" << r.remaining << ",\"items\":[";
                for (std::size_t i = 0; i < r.items.size(); ++i) {
                    if (i > 0) o << ",";
                    const auto& x = r.items[i];
                    o << "{\"course_id\":" << jsonStr(x.course_id)
                      << ",\"course_name\":" << jsonStr(x.course_name)
                      << ",\"credits\":" << x.credits
                      << ",\"department_code\":" << jsonStr(x.department_code)
                      << ",\"open_class_count\":" << x.open_class_count
                      << ",\"match_by\":" << jsonStr(x.match_by) << "}";
                }
                o << "]}";
                std::cout << o.str() << std::endl;
            } else {
                std::cout << "[" << r.status << "] total=" << r.total_matches
                          << " returned=" << r.returned_count << " remaining=" << r.remaining << "\n";
                for (const auto& x : r.items) {
                    std::cout << "  [" << x.match_by << "] " << x.course_id << " - " << x.course_name
                              << " (" << x.credits << " TC, lop mo: " << x.open_class_count << ")\n";
                }
            }
        } else if (cmd == "special") {
            auto r = core::specialEnroll(reg, a.size() >= 2 ? a[1] : "", a.size() >= 3 ? a[2] : "",
                                         a.size() >= 4 ? a[3] : "", nowTimestamp());
            if (jsonMode) std::cout << opResultJson(r) << std::endl;
            else printOp(r);
        } else if (cmd == "capacity") {
            int cap = -1;
            if (a.size() < 3 || !parseInt(a[2], cap)) {
                if (jsonMode) std::cout << "{\"status\":\"INVALID_CAPACITY\",\"message\":\"Si so sai\"}" << std::endl;
                else std::cout << "[INVALID_CAPACITY]\n";
                continue;
            }
            auto r = core::updateCapacity(reg, a[1], cap, nowTimestamp());
            if (jsonMode) std::cout << opResultJson(r) << std::endl;
            else printOp(r);
        } else if (cmd == "open") {
            int day = 0, st = 0, en = 0, cap = 0;
            if (a.size() < 9 || !parseInt(a[4], day) || !parseInt(a[5], st) ||
                !parseInt(a[6], en) || !parseInt(a[8], cap)) {
                if (jsonMode) std::cout << "{\"status\":\"INVALID_INPUT\",\"message\":\"Tham so mo lop sai\"}" << std::endl;
                else std::cout << "[INVALID_INPUT]\n";
                continue;
            }
            auto r = core::openExtraClass(reg, a[1], a[2], a[3], {day, st, en}, a[7], cap);
            if (jsonMode) std::cout << opResultJson(r) << std::endl;
            else printOp(r);
        } else if (cmd == "save") {
            auto sr = persistence::saveCsv(reg, a.size() >= 2 ? a[1] : dataDir);
            if (jsonMode) {
                std::cout << "{\"status\":" << jsonStr(sr.ok ? "OK" : "ERROR")
                          << ",\"message\":" << jsonStr(sr.ok ? "Da luu 5 tep CSV" : sr.error)
                          << "}" << std::endl;
            } else {
                std::cout << (sr.ok ? "[OK] Da luu 5 tep CSV.\n" : ("[ERROR] " + sr.error + "\n"));
            }
        } else {
            if (jsonMode) std::cout << "{\"status\":\"UNKNOWN_COMMAND\",\"message\":" << jsonStr(cmd) << "}" << std::endl;
            else std::cout << "[UNKNOWN_COMMAND] " << cmd << "\n";
        }
    }
    return 0;
}
