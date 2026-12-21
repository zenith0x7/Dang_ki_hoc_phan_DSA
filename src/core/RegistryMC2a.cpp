#include "core/Registry.h"

#include "core/TextNormalizer.h"
#include "dsa/Algorithms.h"

namespace core {

// MC2(a): Loc lop theo [creditMin, creditMax], thu day va tuy chon khoa;
// sap xep giam dan theo available_slots, hoa thi tang dan theo class_id (ASCII).
FilterResult filterClasses(const Registry& reg, int creditMin, int creditMax, int day,
                           const std::string& departmentCodeRaw) {
    FilterResult res;

    // Buoc 1: Chan tham so sai (EC17, EC-MC2a.1).
    if (creditMin < 0 || creditMax < 0 || creditMin > creditMax || day < 2 || day > 8) {
        res.status = "INVALID_PARAMETER";
        res.message = "Tham so loc khong hop le";
        return res;
    }

    // Chuan hoa ma khoa neu co truyen (rong coi nhu bo loc khoa).
    bool hasDept = false;
    std::string deptCode;
    std::string deptTrim = trimWhitespace(departmentCodeRaw);
    if (!deptTrim.empty()) {
        hasDept = true;
        KeyNormResult dn = normalizeKey(deptTrim);
        if (!dn.valid) {
            res.status = "OK";
            return res;
        }
        deptCode = dn.normalized;
    }

    // Buoc 2: Dung tim nhi phan tren dayIndex[day] da sap theo (credits, class_id).
    const auto& arr = reg.dayIndex[day];
    auto creditsOf = [&](int clsIdx) {
        return reg.courses[*reg.courseIndex.find(reg.classes[clsIdx].course_id)].credits;
    };

    std::size_t lo = dsa::lowerBound(arr, creditMin, [&](int clsIdx, int key) {
        return creditsOf(clsIdx) < key;
    });
    std::size_t hi = dsa::upperBound(arr, creditMax, [&](int key, int clsIdx) {
        return key < creditsOf(clsIdx);
    });

    // Buoc 3: Loc khoa tren doan [lo, hi) (neu co).
    std::vector<int> matched;
    for (std::size_t i = lo; i < hi; ++i) {
        int clsIdx = arr[i];
        if (hasDept) {
            const Course& crs = reg.courses[*reg.courseIndex.find(reg.classes[clsIdx].course_id)];
            if (crs.department_code != deptCode) continue;
        }
        matched.push_back(clsIdx);
    }

    // Buoc 4: Sap xep tap ket qua bang Merge Sort tu cai theo ClassSlotComparator.
    dsa::mergeSort(matched, ClassSlotComparator{&reg});

    for (int clsIdx : matched) res.items.push_back(buildClassView(reg, clsIdx));
    res.status = "OK";
    return res;
}

}  // namespace core
