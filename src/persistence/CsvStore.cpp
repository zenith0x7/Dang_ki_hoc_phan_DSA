#include "persistence/CsvStore.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "core/TextNormalizer.h"
#include "dsa/Algorithms.h"
#include "dsa/HashTable.h"

namespace persistence {

namespace {

// Tach 1 dong CSV co ho tro dau ngoac kep "...".
std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> cols;
    std::string cur;
    bool inQuote = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuote) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') {
                cur.push_back('"');
                ++i;
            } else if (c == '"') {
                inQuote = false;
            } else {
                cur.push_back(c);
            }
        } else if (c == '"') {
            inQuote = true;
        } else if (c == ',') {
            cols.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur.push_back(c);
        }
    }
    cols.push_back(cur);
    return cols;
}

std::string csvEscape(const std::string& s) {
    if (s.find_first_of(",\"\n\r") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out.push_back('"');
        out.push_back(c);
    }
    out.push_back('"');
    return out;
}

bool toInt(const std::string& raw, int& out) {
    std::string s = core::trimWhitespace(raw);
    if (s.empty()) return false;
    try {
        std::size_t pos = 0;
        long long v = std::stoll(s, &pos);
        if (pos != s.size() || v < -2147483648LL || v > 2147483647LL) return false;
        out = static_cast<int>(v);
        return true;
    } catch (...) {
        return false;
    }
}

bool toInt64(const std::string& raw, int64_t& out) {
    std::string s = core::trimWhitespace(raw);
    if (s.empty()) return false;
    try {
        std::size_t pos = 0;
        long long v = std::stoll(s, &pos);
        if (pos != s.size()) return false;
        out = static_cast<int64_t>(v);
        return true;
    } catch (...) {
        return false;
    }
}

bool toBool(const std::string& raw, bool& out) {
    std::string s = core::normalizeSearch(raw);
    if (s == "true" || s == "1") { out = true; return true; }
    if (s == "false" || s == "0") { out = false; return true; }
    return false;
}

// Doc tat ca cac dong du lieu (bo dong header va dong rong) kem so thu tu dong.
bool readCsvRows(const std::filesystem::path& path,
                 std::vector<std::pair<int, std::vector<std::string>>>& rows) {
    std::ifstream fin(path);
    if (!fin.is_open()) return false;
    std::string line;
    int lineNo = 0;
    if (std::getline(fin, line)) ++lineNo;  // Bo dong header
    while (std::getline(fin, line)) {
        ++lineNo;
        if (!core::trimWhitespace(line).empty()) {
            rows.push_back({lineNo, splitCsv(line)});
        }
    }
    return true;
}

struct StoredCounter {
    std::string id;
    int a = -1, b = -1, c = -1;  // students: current_credits; classes: enrolled, special, waitlist
};

struct RawEnr {
    int lineNo = 0;
    std::string sid, cid, crsid, enrolledAt, reason;
    bool isSpecial = false;
};

struct RawWait {
    int lineNo = 0;
    std::string sid, cid, crsid, ts;
    int64_t seqNo = 0;
};

}  // namespace

// Nap 5 tep CSV theo thu tu S -> R -> C -> Enrollment -> WaitListEntry (D3 Muc 3.3).
LoadReport loadCsv(core::Registry& reg, const std::string& dirPath) {
    LoadReport rep;
    core::clearRegistry(reg);
    std::filesystem::path base(dirPath);

    auto skipRow = [&](const std::string& file, int lineNo, const std::string& msg) {
        ++rep.rows_skipped;
        rep.warnings.push_back(file + " dong " + std::to_string(lineNo) + ": " + msg);
    };

    // 1. config.csv: k hoac n thieu/am -> tu choi khoi dong (EC03, RB9).
    int64_t savedNextSeq = 1;
    std::vector<std::pair<int, std::vector<std::string>>> cfgRows;
    if (!readCsvRows(base / "config.csv", cfgRows) || cfgRows.empty()) {
        rep.errors.push_back("Khong doc duoc config.csv hoac thieu du lieu k, n");
        return rep;
    }
    int k = -1, n = -1;
    const auto& cCols = cfgRows[0].second;
    if (cCols.size() < 2 || !toInt(cCols[0], k) || !toInt(cCols[1], n) || k < 0 || n < 0) {
        rep.errors.push_back("Tham so k hoac n thieu, sai kieu hoac am");
        return rep;
    }
    if (cCols.size() >= 3 && (!toInt64(cCols[2], savedNextSeq) || savedNextSeq < 1)) {
        savedNextSeq = 1;
        rep.warnings.push_back("config.csv: next_seq_no sai, tu dong tinh lai");
    }
    core::setConfig(reg, k, n, savedNextSeq);

    // 2. students.csv (S)
    std::vector<StoredCounter> stuCounters;
    std::vector<std::pair<int, std::vector<std::string>>> stuRows;
    if (!readCsvRows(base / "students.csv", stuRows)) {
        rep.errors.push_back("Khong mo duoc students.csv");
        return rep;
    }
    for (const auto& [ln, cols] : stuRows) {
        int maxCr = 0;
        if (cols.size() < 6 || !toInt(cols[5], maxCr) || maxCr <= 0) {
            skipRow("students.csv", ln, "thieu cot hoac max_credits sai");
            continue;
        }
        core::Student st{cols[0], cols[1], cols[2], cols[3], cols[4], maxCr, 0, {}, {}};
        std::string err;
        if (!core::addStudent(reg, st, &err)) { skipRow("students.csv", ln, err); continue; }
        ++rep.students_loaded;

        int savedCr = -1;
        if (cols.size() >= 7 && toInt(cols[6], savedCr)) {
            stuCounters.push_back({reg.students.back().student_id, savedCr, -1, -1});
        }
    }

    // 3. courses.csv (R) - course_name rong van hop le theo EC03.
    std::vector<std::pair<int, std::vector<std::string>>> crsRows;
    if (!readCsvRows(base / "courses.csv", crsRows)) {
        rep.errors.push_back("Khong mo duoc courses.csv");
        return rep;
    }
    for (const auto& [ln, cols] : crsRows) {
        int credits = 0;
        if (cols.size() < 4 || !toInt(cols[2], credits) || credits < 1) {
            skipRow("courses.csv", ln, "thieu cot hoac credits sai");
            continue;
        }
        core::Course c;
        c.course_id = cols[0];
        c.course_name = cols[1];
        c.credits = credits;
        c.department_code = cols[3];
        std::string err;
        if (!core::addCourse(reg, c, &err)) { skipRow("courses.csv", ln, err); continue; }
        ++rep.courses_loaded;
    }

    // 4. classes.csv (C)
    std::vector<StoredCounter> clsCounters;
    std::vector<std::pair<int, std::vector<std::string>>> clsRows;
    if (!readCsvRows(base / "classes.csv", clsRows)) {
        rep.errors.push_back("Khong mo duoc classes.csv");
        return rep;
    }
    for (const auto& [ln, cols] : clsRows) {
        int day = 0, sMin = 0, eMin = 0, cap = -1;
        bool isAdded = false;
        if (cols.size() < 9 || !toInt(cols[3], day) || !toInt(cols[4], sMin) ||
            !toInt(cols[5], eMin) || !toInt(cols[7], cap) || !toBool(cols[8], isAdded)) {
            skipRow("classes.csv", ln, "thieu cot hoac sai kieu so/boolean");
            continue;
        }
        core::ClassSection cls;
        cls.class_id = cols[0];
        cls.course_id = cols[1];
        cls.lecturer = cols[2];
        cls.schedule = {day, sMin, eMin};
        cls.room = cols[6];
        cls.max_capacity = cap;
        cls.is_added = isAdded;
        std::string err;
        if (!core::addClass(reg, cls, false, &err)) { skipRow("classes.csv", ln, err); continue; }
        ++rep.classes_loaded;

        StoredCounter sc{reg.classes.back().class_id, -1, -1, -1};
        if (cols.size() >= 10) toInt(cols[9], sc.a);
        if (cols.size() >= 11) toInt(cols[10], sc.b);
        if (cols.size() >= 12) toInt(cols[11], sc.c);
        if (sc.a >= 0 || sc.b >= 0 || sc.c >= 0) clsCounters.push_back(sc);
    }
    core::rebuildDayIndices(reg);

    // 5. enrollments.csv: tach ENROLLED va WAITLISTED, nap ENROLLED truoc roi moi WAITLISTED.
    std::vector<std::pair<int, std::vector<std::string>>> enrRows;
    if (!readCsvRows(base / "enrollments.csv", enrRows)) {
        rep.errors.push_back("Khong mo duoc enrollments.csv");
        return rep;
    }
    std::vector<RawEnr> rawEnr;
    std::vector<RawWait> rawWait;
    for (const auto& [ln, cols] : enrRows) {
        if (cols.size() < 9) { skipRow("enrollments.csv", ln, "thieu cot"); continue; }
        auto typeN = core::normalizeKey(cols[0]);
        auto sN = core::normalizeKey(cols[1]);
        auto cN = core::normalizeKey(cols[2]);
        auto crsN = core::normalizeKey(cols[3]);
        if (!typeN.valid || !sN.valid || !cN.valid || !crsN.valid) {
            skipRow("enrollments.csv", ln, "ma dinh danh khong hop le");
            continue;
        }
        if (typeN.normalized == "ENROLLED") {
            bool isSp = false;
            std::string reason = core::trimWhitespace(cols[6]);
            if (!toBool(cols[5], isSp) || (isSp && reason.empty())) {
                skipRow("enrollments.csv", ln, "is_special sai hoac thieu special_reason");
                continue;
            }
            rawEnr.push_back({ln, sN.normalized, cN.normalized, crsN.normalized,
                              core::trimWhitespace(cols[4]), reason, isSp});
        } else if (typeN.normalized == "WAITLISTED") {
            int64_t seq = 0;
            if (!toInt64(cols[7], seq) || seq < 1) {
                skipRow("enrollments.csv", ln, "seq_no khong hop le");
                continue;
            }
            rawWait.push_back({ln, sN.normalized, cN.normalized, crsN.normalized,
                               core::trimWhitespace(cols[8]), seq});
        } else {
            skipRow("enrollments.csv", ln, "record_type khong hop le");
        }
    }

    // 5a. Nap ENROLLED (kiem tra RB1-RB6 va EC29).
    for (const auto& r : rawEnr) {
        int* sIdx = reg.studentIndex.find(r.sid);
        int* clsIdx = reg.classIndex.find(r.cid);
        if (!sIdx || !clsIdx) { skipRow("enrollments.csv", r.lineNo, "tham chieu mo coi"); continue; }
        const core::Student& st = reg.students[*sIdx];
        const core::ClassSection& cls = reg.classes[*clsIdx];
        const core::Course& crs = reg.courses[*reg.courseIndex.find(cls.course_id)];

        if (cls.course_id != r.crsid || core::findEnrollmentIndex(st, cls.class_id) >= 0 ||
            core::isEnrolledInCourse(st, cls.course_id) || core::findTimeConflict(st, cls.schedule)) {
            skipRow("enrollments.csv", r.lineNo, "vi pham EC03/RB3/RB4/RB6");
            continue;
        }
        if (!r.isSpecial && (core::exceedsCreditLimit(st, crs.credits) ||
                             !core::canAcceptEnrollmentOnLoad(cls, false))) {
            skipRow("enrollments.csv", r.lineNo, "vuot tin chi hoac si so khong co SPECIAL (EC29)");
            continue;
        }
        core::enrollLowLevel(reg, *sIdx, *clsIdx, r.enrolledAt, r.isSpecial, r.reason);
        ++rep.enrollments_loaded;
    }

    // 5b. Sap WAITLISTED theo seq_no tang dan (EC30) va nap (giu ENROLLED neu trung RB6).
    dsa::mergeSort(rawWait, [](const RawWait& a, const RawWait& b) {
        return (a.seqNo != b.seqNo) ? (a.seqNo < b.seqNo) : (a.lineNo < b.lineNo);
    });
    dsa::HashTable<bool> seenSeq(rawWait.size() * 2 + 16);
    int64_t maxSeq = 0;

    for (const auto& r : rawWait) {
        int* sIdx = reg.studentIndex.find(r.sid);
        int* clsIdx = reg.classIndex.find(r.cid);
        if (!sIdx || !clsIdx) { skipRow("enrollments.csv", r.lineNo, "tham chieu cho mo coi"); continue; }
        const core::Student& st = reg.students[*sIdx];
        const core::ClassSection& cls = reg.classes[*clsIdx];
        std::string seqKey = std::to_string(r.seqNo);

        if (cls.course_id != r.crsid || seenSeq.contains(seqKey) ||
            core::findEnrollmentIndex(st, cls.class_id) >= 0 ||
            cls.waitlist.wlContains(st.student_id) ||
            core::isEnrolledInCourse(st, cls.course_id) ||
            core::isWaitlistedInCourse(reg, st, cls.course_id)) {
            skipRow("enrollments.csv", r.lineNo, "muc cho trung/vi pham RB3/RB6");
            continue;
        }
        core::enqueueWaitingLowLevel(reg, *sIdx, *clsIdx, r.seqNo, r.ts);
        seenSeq.insertOrAssign(seqKey, true);
        if (r.seqNo > maxSeq) maxSeq = r.seqNo;
        ++rep.waitlist_loaded;
    }

    // Tinh lai toan bo bo dem va canh bao neu tep co bo dem lech (EC32).
    core::recomputeAllCounters(reg);
    for (const auto& sc : stuCounters) {
        const int* idx = reg.studentIndex.find(sc.id);
        if (idx && reg.students[*idx].current_credits != sc.a) {
            rep.warnings.push_back("EC32: da tinh lai current_credits cho " + sc.id);
        }
    }
    for (const auto& cc : clsCounters) {
        const int* idx = reg.classIndex.find(cc.id);
        if (!idx) continue;
        const auto& cls = reg.classes[*idx];
        if ((cc.a >= 0 && cls.enrolled_count != cc.a) || (cc.b >= 0 && cls.special_count != cc.b) ||
            (cc.c >= 0 && cls.waitlist_count != cc.c)) {
            rep.warnings.push_back("EC32: da tinh lai bo dem si so/cho cho " + cc.id);
        }
    }

    // Khoi phuc next_seq_no = max(savedNextSeq, maxSeq + 1) (EC30).
    reg.next_seq_no = (savedNextSeq > maxSeq + 1) ? savedNextSeq : (maxSeq + 1);
    if (reg.next_seq_no < 1) reg.next_seq_no = 1;

    rep.ok = true;
    return rep;
}

SaveReport saveCsv(const core::Registry& reg, const std::string& dirPath) {
    SaveReport rep;
    std::error_code ec;
    std::filesystem::path base(dirPath);
    std::filesystem::create_directories(base, ec);
    if (ec) { rep.error = "Khong tao duoc thu muc: " + ec.message(); return rep; }

    {
        std::ofstream f(base / "config.csv");
        if (!f) { rep.error = "Khong ghi duoc config.csv"; return rep; }
        f << "k,n,next_seq_no\n"
          << reg.waitlist_threshold_k << "," << reg.max_extra_classes_n << ","
          << reg.next_seq_no << "\n";
    }
    {
        std::ofstream f(base / "students.csv");
        if (!f) { rep.error = "Khong ghi duoc students.csv"; return rep; }
        f << "student_id,full_name,email,major_code,cohort,max_credits\n";
        for (const auto& s : reg.students) {
            f << csvEscape(s.student_id) << "," << csvEscape(s.full_name) << ","
              << csvEscape(s.email) << "," << csvEscape(s.major_code) << ","
              << csvEscape(s.cohort) << "," << s.max_credits << "\n";
        }
    }
    {
        std::ofstream f(base / "courses.csv");
        if (!f) { rep.error = "Khong ghi duoc courses.csv"; return rep; }
        f << "course_id,course_name,credits,department_code\n";
        for (const auto& c : reg.courses) {
            f << csvEscape(c.course_id) << "," << csvEscape(c.course_name) << ","
              << c.credits << "," << csvEscape(c.department_code) << "\n";
        }
    }
    {
        std::ofstream f(base / "classes.csv");
        if (!f) { rep.error = "Khong ghi duoc classes.csv"; return rep; }
        f << "class_id,course_id,lecturer,day,start_minute,end_minute,room,max_capacity,is_added\n";
        for (const auto& c : reg.classes) {
            f << csvEscape(c.class_id) << "," << csvEscape(c.course_id) << ","
              << csvEscape(c.lecturer) << "," << c.schedule.day << "," << c.schedule.start_minute
              << "," << c.schedule.end_minute << "," << csvEscape(c.room) << "," << c.max_capacity
              << "," << (c.is_added ? "true" : "false") << "\n";
        }
    }
    {
        std::ofstream f(base / "enrollments.csv");
        if (!f) { rep.error = "Khong ghi duoc enrollments.csv"; return rep; }
        f << "record_type,student_id,class_id,course_id,enrolled_at,is_special,special_reason,seq_no,timestamp\n";
        for (const auto& s : reg.students) {
            for (const auto& e : s.enrollments) {
                f << "ENROLLED," << csvEscape(e.student_id) << "," << csvEscape(e.class_id) << ","
                  << csvEscape(e.course_id) << "," << csvEscape(e.enrolled_at) << ","
                  << (e.is_special ? "true" : "false") << "," << csvEscape(e.special_reason)
                  << ",,\n";
            }
        }
        for (const auto& cls : reg.classes) {
            for (const auto& w : cls.waitlist.wlToVector()) {
                f << "WAITLISTED," << csvEscape(w.student_id) << "," << csvEscape(cls.class_id)
                  << "," << csvEscape(cls.course_id) << ",,,," << w.seq_no << ","
                  << csvEscape(w.timestamp) << "\n";
            }
        }
    }
    rep.ok = true;
    return rep;
}

}  // namespace persistence
