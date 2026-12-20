#include "core/Registry.h"

#include "core/TextNormalizer.h"

namespace core {

// YCDX1: Chuyen lop cung hoc phan nguyen tu (kiem tra het truoc, ghi sau).
// Thu tu kiem tra loi Output 5:
// INVALID_INPUT -> STUDENT_NOT_FOUND -> CLASS_NOT_FOUND -> SAME_CLASS
// -> NOT_ENROLLED -> DIFFERENT_COURSE -> CLASS_FULL -> TIME_CONFLICT.
OpResult transferClass(Registry& reg, const std::string& studentIdRaw,
                       const std::string& oldClassIdRaw, const std::string& newClassIdRaw,
                       const std::string& timestamp) {
    OpResult res;
    KeyNormResult sNorm = normalizeKey(studentIdRaw);
    KeyNormResult oldNorm = normalizeKey(oldClassIdRaw);
    KeyNormResult newNorm = normalizeKey(newClassIdRaw);
    if (sNorm.is_empty || oldNorm.is_empty || newNorm.is_empty) {
        res.status = "INVALID_INPUT"; return res;
    }

    int* sIdx = sNorm.valid ? reg.studentIndex.find(sNorm.normalized) : nullptr;
    if (!sIdx) { res.status = "STUDENT_NOT_FOUND"; return res; }
    int* oldIdx = oldNorm.valid ? reg.classIndex.find(oldNorm.normalized) : nullptr;
    int* newIdx = newNorm.valid ? reg.classIndex.find(newNorm.normalized) : nullptr;
    if (!oldIdx || !newIdx) { res.status = "CLASS_NOT_FOUND"; return res; }

    // EC18: SAME_CLASS kiem tra truoc NOT_ENROLLED.
    if (*oldIdx == *newIdx) { res.status = "SAME_CLASS"; return res; }

    const Student& st = reg.students[*sIdx];
    const ClassSection& oldCls = reg.classes[*oldIdx];
    const ClassSection& newCls = reg.classes[*newIdx];

    if (findEnrollmentIndex(st, oldCls.class_id) < 0) { res.status = "NOT_ENROLLED"; return res; }
    if (oldCls.course_id != newCls.course_id) { res.status = "DIFFERENT_COURSE"; return res; }
    if (newCls.availableSlots() <= 0) {
        res.status = "CLASS_FULL";
        res.message = "Lop dich da day, giu nguyen lop cu";
        res.suggestions = suggestAlternatives(reg, st.student_id, oldCls.course_id, oldCls.class_id).items;
        return res;
    }

    // So trung lich voi moi lop ENROLLED tru chinh oldCls (EC18); khong xet RB5 (EC26).
    std::string conflictId;
    if (findTimeConflict(st, newCls.schedule, &conflictId, oldCls.class_id)) {
        res.status = "TIME_CONFLICT";
        res.conflict_class_id = conflictId;
        res.message = "Trung lich voi lop " + conflictId;
        res.suggestions = suggestAlternatives(reg, st.student_id, oldCls.course_id, oldCls.class_id).items;
        return res;
    }

    // Moi dieu kien da dat -> chuyen nguyen tu va giu co SPECIAL neu co.
    Enrollment oldEn;
    unenrollLowLevel(reg, *sIdx, *oldIdx, &oldEn);
    enrollLowLevel(reg, *sIdx, *newIdx, timestamp, oldEn.is_special, oldEn.special_reason);

    // Chi don hang cho lop cu khi lop cu phat sinh cho trong that (EC28).
    if (reg.classes[*oldIdx].enrolled_count < reg.classes[*oldIdx].max_capacity) {
        res.promotion = fillVacancies(reg, *oldIdx, timestamp);
    }
    res.status = "TRANSFERRED";
    res.timestamp = timestamp;
    res.message = "Chuyen lop thanh cong";
    return res;
}

}  // namespace core
