#include "core/Registry.h"

#include "core/TextNormalizer.h"
#include "dsa/Algorithms.h"

namespace core {

// YCDX2: Goi y cac lop thay the cung hoc phan, con cho trong va khong trung lich ENROLLED.
// Thu tu kiem tra loi Output 6:
// INVALID_INPUT -> STUDENT_NOT_FOUND -> COURSE_NOT_FOUND -> CLASS_NOT_FOUND (exclude_class_id).
SuggestAlternativesResult suggestAlternatives(const Registry& reg, const std::string& studentIdRaw,
                                              const std::string& courseIdRaw,
                                              const std::string& excludeClassIdRaw) {
    SuggestAlternativesResult res;

    // Buoc 1: Chuan hoa va tra bang bam studentIndex, courseIndex trong O(1) trung binh.
    KeyNormResult sNorm = normalizeKey(studentIdRaw);
    KeyNormResult cNorm = normalizeKey(courseIdRaw);
    if (sNorm.is_empty || cNorm.is_empty) {
        res.status = "INVALID_INPUT";
        res.message = "student_id hoac course_id rong";
        return res;
    }

    const int* sIdx = sNorm.valid ? reg.studentIndex.find(sNorm.normalized) : nullptr;
    if (!sIdx) {
        res.status = "STUDENT_NOT_FOUND";
        res.message = "Khong tim thay sinh vien";
        return res;
    }
    const int* crsIdx = cNorm.valid ? reg.courseIndex.find(cNorm.normalized) : nullptr;
    if (!crsIdx) {
        res.status = "COURSE_NOT_FOUND";
        res.message = "Khong tim thay hoc phan";
        return res;
    }

    // Buoc 2: Xu ly lop loai tru tuy chon exclude_class_id.
    const Student& st = reg.students[*sIdx];
    std::string excludeId;
    std::string ignoreScheduleId;  // Chi bo qua lich lop cu neu SV dang ENROLLED dung lop do
    std::string exTrim = trimWhitespace(excludeClassIdRaw);
    if (!exTrim.empty()) {
        KeyNormResult exNorm = normalizeKey(exTrim);
        const int* exIdx = exNorm.valid ? reg.classIndex.find(exNorm.normalized) : nullptr;
        if (!exIdx) {
            res.status = "CLASS_NOT_FOUND";
            res.message = "Khong tim thay exclude_class_id";
            return res;
        }
        excludeId = exNorm.normalized;
        if (reg.classes[*exIdx].course_id == cNorm.normalized &&
            findEnrollmentIndex(st, excludeId) >= 0) {
            ignoreScheduleId = excludeId;
        }
    }

    // Buoc 3: Duyet c lop cung mon qua Course.classes, loc con cho va khong trung lich (RB4, EC08).
    std::vector<int> candidates;
    for (int clsIdx : reg.courses[*crsIdx].classes) {
        const ClassSection& cls = reg.classes[clsIdx];
        if (!excludeId.empty() && cls.class_id == excludeId) continue;
        if (cls.availableSlots() <= 0) continue;
        if (findTimeConflict(st, cls.schedule, nullptr, ignoreScheduleId)) continue;
        candidates.push_back(clsIdx);
    }

    // Buoc 4: Sap xep giam dan theo available_slots, hoa theo class_id tang dan bang Merge Sort.
    dsa::mergeSort(candidates, ClassSlotComparator{&reg});

    for (int clsIdx : candidates) res.items.push_back(buildClassView(reg, clsIdx));
    res.status = "OK";
    if (res.items.empty()) {
        res.message = "Hien khong co lop thay the cung hoc phan con cho va khop lich trong";
    }
    return res;
}

}  // namespace core
