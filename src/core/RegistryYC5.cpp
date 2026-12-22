#include "core/Registry.h"

#include "core/TextNormalizer.h"

namespace core {

// YCDX5: Ghi danh dac cach bat buoc do Phong Dao tao thuc hien.
// Mien tru si so, hang cho va max_credits; van bat buoc kiem tra:
// INVALID_INPUT -> STUDENT_NOT_FOUND -> CLASS_NOT_FOUND -> MISSING_REASON
// -> ALREADY_ENROLLED -> DUPLICATE_COURSE -> TIME_CONFLICT.
OpResult specialEnroll(Registry& reg, const std::string& studentIdRaw,
                       const std::string& classIdRaw, const std::string& specialReasonRaw,
                       const std::string& timestamp) {
    OpResult res;
    KeyNormResult sNorm = normalizeKey(studentIdRaw);
    KeyNormResult cNorm = normalizeKey(classIdRaw);
    if (sNorm.is_empty || cNorm.is_empty) { res.status = "INVALID_INPUT"; return res; }

    int* sIdx = sNorm.valid ? reg.studentIndex.find(sNorm.normalized) : nullptr;
    if (!sIdx) { res.status = "STUDENT_NOT_FOUND"; return res; }
    int* clsIdx = cNorm.valid ? reg.classIndex.find(cNorm.normalized) : nullptr;
    if (!clsIdx) { res.status = "CLASS_NOT_FOUND"; return res; }

    std::string reason = trimWhitespace(specialReasonRaw);
    if (reason.empty()) {
        res.status = "MISSING_REASON";
        res.message = "Bat buoc nhap ly do dac cach";
        return res;
    }

    const Student& st = reg.students[*sIdx];
    const ClassSection& cls = reg.classes[*clsIdx];
    if (findEnrollmentIndex(st, cls.class_id) >= 0) { res.status = "ALREADY_ENROLLED"; return res; }
    if (isEnrolledInCourse(st, cls.course_id)) {
        res.status = "DUPLICATE_COURSE";
        res.message = "Da hoc lop khac cung mon, hay dung Chuyen lop (YCDX1)";
        return res;
    }
    std::string conflictId;
    if (findTimeConflict(st, cls.schedule, &conflictId)) {
        res.status = "TIME_CONFLICT";
        res.conflict_class_id = conflictId;
        res.message = "Trung lich voi lop " + conflictId;
        return res;
    }

    // Tu dong go muc cho cua SV tai lop nay (EC24) hoac lop khac cung mon (EC25a), khong don ai.
    const auto sameCourse = reg.courses[*reg.courseIndex.find(cls.course_id)].classes;
    for (int otherIdx : sameCourse) {
        if (reg.classes[otherIdx].waitlist.wlContains(st.student_id)) {
            removeWaitingLowLevel(reg, *sIdx, otherIdx);
            res.removed_waitlist_class_id = reg.classes[otherIdx].class_id;
            break;
        }
    }

    enrollLowLevel(reg, *sIdx, *clsIdx, timestamp, true, reason);
    res.status = "ENROLLED_SPECIAL";
    res.timestamp = timestamp;
    res.message = "Ghi danh dac cach thanh cong";
    return res;
}

}  // namespace core
