#include "core/Registry.h"

#include "core/TextNormalizer.h"

namespace core {

// MC2(b): Repeatedly extracts earliest seq_no candidate from W[class_id] while real vacancies
// exist (enrolled_count < max_capacity), re-validating RB2-RB5 (RB8 Auto-Evict).
PromotionReport fillVacancies(Registry& reg, int classIdx, const std::string& timestamp) {
    PromotionReport report;
    ClassSection& cls = reg.classes[classIdx];
    Course& crs = reg.courses[*reg.courseIndex.find(cls.course_id)];

    while (cls.enrolled_count < cls.max_capacity && !cls.waitlist.empty()) {
        dsa::WaitListEntry cand;
        if (!cls.waitlist.wlPopFront(cand)) {
            break;
        }
        cls.waitlist_count = cls.waitlist.size();
        --crs.total_waitlist;

        int* sIdxPtr = reg.studentIndex.find(cand.student_id);
        if (!sIdxPtr) {
            continue;
        }
        int sIdx = *sIdxPtr;
        Student& st = reg.students[sIdx];

        // Remove class_id from student's waitlisted tracking list.
        for (std::size_t i = 0; i < st.waitlisted_class_ids.size(); ++i) {
            if (st.waitlisted_class_ids[i] == cls.class_id) {
                st.waitlisted_class_ids.erase(st.waitlisted_class_ids.begin() +
                                              static_cast<std::ptrdiff_t>(i));
                break;
            }
        }

        // Re-check RB3, RB4, RB5 at promotion time (RB8).
        if (isEnrolledInCourse(st, cls.course_id)) {
            report.evicted.push_back(
                EvictedCandidate{cand.student_id, cand.seq_no, "DUPLICATE_COURSE", ""});
            continue;
        }
        std::string conflictId;
        if (findTimeConflict(st, cls.schedule, &conflictId)) {
            report.evicted.push_back(
                EvictedCandidate{cand.student_id, cand.seq_no, "TIME_CONFLICT", conflictId});
            continue;
        }
        if (exceedsCreditLimit(st, crs.credits)) {
            report.evicted.push_back(
                EvictedCandidate{cand.student_id, cand.seq_no, "CREDIT_LIMIT", ""});
            continue;
        }

        enrollLowLevel(reg, sIdx, classIdx, timestamp, false, "");
        report.promoted.push_back(PromotedCandidate{cand.student_id, cand.seq_no});
    }

    if (cls.enrolled_count < cls.max_capacity && cls.waitlist.empty()) {
        report.waitlist_empty = true;
    }
    return report;
}

// YCĐX3 (VIEW_RANK): Dynamic 1-based waitlist rank "Hang r/T" in O(r).
OpResult waitlistRank(const Registry& reg, const std::string& studentIdRaw,
                      const std::string& classIdRaw) {
    OpResult res;
    KeyNormResult sNorm = normalizeKey(studentIdRaw);
    KeyNormResult cNorm = normalizeKey(classIdRaw);
    if (sNorm.is_empty || cNorm.is_empty) {
        res.status = "INVALID_INPUT";
        res.message = "student_id hoac class_id khong duoc rong";
        return res;
    }
    const int* sIdxPtr = sNorm.valid ? reg.studentIndex.find(sNorm.normalized) : nullptr;
    if (!sIdxPtr) {
        res.status = "STUDENT_NOT_FOUND";
        res.message = "Khong tim thay sinh vien";
        return res;
    }
    const int* clsIdxPtr = cNorm.valid ? reg.classIndex.find(cNorm.normalized) : nullptr;
    if (!clsIdxPtr) {
        res.status = "CLASS_NOT_FOUND";
        res.message = "Khong tim thay lop hoc phan";
        return res;
    }

    const Student& st = reg.students[*sIdxPtr];
    const ClassSection& cls = reg.classes[*clsIdxPtr];
    int rank = cls.waitlist.wlRank(st.student_id);
    if (rank <= 0) {
        res.status = "NOT_WAITLISTED";
        res.message = "Sinh vien khong nam trong danh sach cho cua lop nay";
        return res;
    }

    res.status = "RANK";
    res.rank = rank;
    res.waitlist_total = cls.waitlist.size();
    const dsa::WaitListEntry* entry = cls.waitlist.wlFind(st.student_id);
    if (entry) {
        res.seq_no = entry->seq_no;
        res.timestamp = entry->timestamp;
    }
    res.message = "Hang " + std::to_string(res.rank) + "/" + std::to_string(res.waitlist_total);
    return res;
}

// YCĐX3 (LEAVE_WAITLIST): O(1) avg arbitrary withdrawal from W[class_id] without promotion.
OpResult withdrawWaitlist(Registry& reg, const std::string& studentIdRaw,
                          const std::string& classIdRaw) {
    OpResult res;
    KeyNormResult sNorm = normalizeKey(studentIdRaw);
    KeyNormResult cNorm = normalizeKey(classIdRaw);
    if (sNorm.is_empty || cNorm.is_empty) {
        res.status = "INVALID_INPUT";
        res.message = "student_id hoac class_id khong duoc rong";
        return res;
    }
    int* sIdxPtr = sNorm.valid ? reg.studentIndex.find(sNorm.normalized) : nullptr;
    if (!sIdxPtr) {
        res.status = "STUDENT_NOT_FOUND";
        res.message = "Khong tim thay sinh vien";
        return res;
    }
    int* clsIdxPtr = cNorm.valid ? reg.classIndex.find(cNorm.normalized) : nullptr;
    if (!clsIdxPtr) {
        res.status = "CLASS_NOT_FOUND";
        res.message = "Khong tim thay lop hoc phan";
        return res;
    }

    int sIdx = *sIdxPtr;
    int clsIdx = *clsIdxPtr;
    dsa::WaitListEntry removed;
    if (!removeWaitingLowLevel(reg, sIdx, clsIdx, &removed)) {
        res.status = "NOT_WAITLISTED";
        res.message = "Sinh vien khong nam trong danh sach cho cua lop nay";
        return res;
    }

    res.status = "LEFT_WAITLIST";
    res.seq_no = removed.seq_no;
    res.waitlist_total = reg.classes[clsIdx].waitlist_count;
    res.message = "Rut khoi danh sach cho thanh cong";
    return res;
}

}  // namespace core
