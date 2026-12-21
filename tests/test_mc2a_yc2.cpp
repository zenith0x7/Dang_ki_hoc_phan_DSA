#include <algorithm>
#include <random>
#include <string>
#include <vector>

#include "core/Registry.h"
#include "dsa/Algorithms.h"
#include "test_common.h"

using namespace core;
using namespace testutil;

static void testMergeSortMS1toMS4() {
    // D3 Section 7.1 exact example: _03 (76/75), _01 (75/75), _04 (8 slots), _02 (8 slots)
    {
        Registry reg;
        setConfig(reg, 1, 2, 1);
        addCourse(reg, makeCourse("DASA230179", "DSA", 3, "FIT"));
        addClass(reg, makeClass("DASA230179_03", "DASA230179", "GV", 2, 420, 570, "R", 75));
        addClass(reg, makeClass("DASA230179_01", "DASA230179", "GV", 2, 420, 570, "R", 75));
        addClass(reg, makeClass("DASA230179_04", "DASA230179", "GV", 2, 420, 570, "R", 75));
        addClass(reg, makeClass("DASA230179_02", "DASA230179", "GV", 2, 420, 570, "R", 75));
        reg.classes[0].enrolled_count = 76;  // special overflow -> available_slots = 0
        reg.classes[0].special_count = 1;
        reg.classes[1].enrolled_count = 75;  // full -> 0
        reg.classes[2].enrolled_count = 67;  // 8 slots
        reg.classes[3].enrolled_count = 67;  // 8 slots

        std::vector<int> idxs = {0, 1, 2, 3};
        dsa::mergeSort(idxs, ClassSlotComparator{&reg});
        CHECK_EQ(reg.classes[idxs[0]].class_id, std::string("DASA230179_02"));
        CHECK_EQ(reg.classes[idxs[1]].class_id, std::string("DASA230179_04"));
        CHECK_EQ(reg.classes[idxs[2]].class_id, std::string("DASA230179_01"));
        CHECK_EQ(reg.classes[idxs[3]].class_id, std::string("DASA230179_03"));
    }

    // MS1 (random), MS2 (70% zeros), MS3 (reverse), MS4 (already sorted) vs std::stable_sort
    struct Item {
        int slots;
        std::string id;
    };
    auto cmp = [](const Item& a, const Item& b) {
        if (a.slots != b.slots) return a.slots > b.slots;
        return a.id < b.id;
    };

    const int N = 1500;
    std::mt19937 rng(25162136);
    std::uniform_int_distribution<int> distAll(0, 75);
    std::uniform_int_distribution<int> distPct(0, 99);

    auto runCheck = [&](std::vector<Item> a) {
        std::vector<Item> expected = a;
        std::stable_sort(expected.begin(), expected.end(), cmp);
        dsa::mergeSort(a, cmp);
        CHECK_EQ(a.size(), expected.size());
        for (std::size_t i = 0; i < a.size(); ++i) {
            CHECK_EQ(a[i].slots, expected[i].slots);
            CHECK_EQ(a[i].id, expected[i].id);
        }
    };

    // MS1: random
    std::vector<Item> ms1;
    ms1.reserve(N);
    for (int i = 0; i < N; ++i) {
        ms1.push_back(Item{distAll(rng), "CLS_" + std::to_string(10000 + i)});
    }
    runCheck(ms1);

    // MS2: 70% zeros
    std::vector<Item> ms2;
    ms2.reserve(N);
    for (int i = 0; i < N; ++i) {
        int s = (distPct(rng) < 70) ? 0 : (1 + (distAll(rng) % 75));
        ms2.push_back(Item{s, "CLS_" + std::to_string(10000 + i)});
    }
    runCheck(ms2);

    // MS3: reverse sorted (ascending slots, descending id)
    std::vector<Item> ms3 = ms1;
    std::sort(ms3.begin(), ms3.end(), [&](const Item& a, const Item& b) { return cmp(b, a); });
    runCheck(ms3);

    // MS4: already sorted (early-exit boundary check)
    std::vector<Item> ms4 = ms1;
    std::sort(ms4.begin(), ms4.end(), cmp);
    runCheck(ms4);
}

static void testBinarySearchBounds() {
    std::vector<int> arr = {1, 2, 2, 2, 3, 3, 5};
    auto lo2 = dsa::lowerBound(arr, 2, [](int elem, int k) { return elem < k; });
    auto hi2 = dsa::upperBound(arr, 2, [](int k, int elem) { return k < elem; });
    CHECK_EQ(lo2, static_cast<std::size_t>(1));
    CHECK_EQ(hi2, static_cast<std::size_t>(4));

    auto lo4 = dsa::lowerBound(arr, 4, [](int elem, int k) { return elem < k; });
    auto hi4 = dsa::upperBound(arr, 4, [](int k, int elem) { return k < elem; });
    CHECK_EQ(lo4, hi4);  // Empty range [6, 6)
}

static void testMC2aFilterClasses() {
    Registry reg;
    setConfig(reg, 0, 2, 1);  // k = 0 so 1 waitlisted student enables openExtraClass
    addCourse(reg, makeCourse("C2_FIT", "Two Credit FIT", 2, "FIT"));
    addCourse(reg, makeCourse("C3_FIT", "Three Credit FIT", 3, "FIT"));
    addCourse(reg, makeCourse("C3_MTH", "Three Credit Math", 3, "MATH"));
    addCourse(reg, makeCourse("C4_FIT", "Four Credit FIT", 4, "FIT"));
    addStudent(reg, makeStudent("SV1", "Vinh", 20));
    addStudent(reg, makeStudent("SV2", "An", 20));

    addClass(reg, makeClass("C2_FIT_01", "C2_FIT", "GV", 2, 420, 540, "R1", 0));  // EC06 cap=0
    addClass(reg, makeClass("C3_FIT_02", "C3_FIT", "GV", 2, 420, 570, "R2", 5));
    addClass(reg, makeClass("C3_FIT_01", "C3_FIT", "GV", 2, 570, 720, "R3", 5));
    addClass(reg, makeClass("C3_MTH_01", "C3_MTH", "GV", 2, 720, 870, "R4", 10));
    addClass(reg, makeClass("C4_FIT_01", "C4_FIT", "GV", 2, 870, 1020, "R5", 1));

    // EC-MC2a.1: invalid parameters
    CHECK_EQ(filterClasses(reg, 4, 2, 2).status, std::string("INVALID_PARAMETER"));
    CHECK_EQ(filterClasses(reg, -1, 3, 2).status, std::string("INVALID_PARAMETER"));
    CHECK_EQ(filterClasses(reg, 2, 3, 1).status, std::string("INVALID_PARAMETER"));
    CHECK_EQ(filterClasses(reg, 2, 3, 9).status, std::string("INVALID_PARAMETER"));

    // EC-MC2a.2: single-point credit interval [3, 3]
    auto p3 = filterClasses(reg, 3, 3, 2);
    CHECK_EQ(p3.status, std::string("OK"));
    CHECK_EQ(static_cast<int>(p3.items.size()), 3);
    // Order: C3_MTH_01 (10), C3_FIT_01 (5), C3_FIT_02 (5) -> EC-MC2a.4 ASCII tie-break!
    CHECK_EQ(p3.items[0].class_id, std::string("C3_MTH_01"));
    CHECK_EQ(p3.items[1].class_id, std::string("C3_FIT_01"));
    CHECK_EQ(p3.items[2].class_id, std::string("C3_FIT_02"));

    // Department filter
    auto fitOnly = filterClasses(reg, 2, 4, 2, "  fit ");
    CHECK_EQ(fitOnly.status, std::string("OK"));
    CHECK_EQ(static_cast<int>(fitOnly.items.size()), 4);
    CHECK_EQ(fitOnly.items[3].class_id, std::string("C2_FIT_01"));  // cap=0 at bottom

    // EC-MC2a.3: no matching day or department
    auto emptyDay = filterClasses(reg, 2, 4, 7);
    CHECK_EQ(emptyDay.status, std::string("OK"));
    CHECK(emptyDay.items.empty());

    // EC-MC2a.5: fill last slot of C4_FIT_01 -> drops to available_slots = 0 at end
    CHECK_EQ(registerClass(reg, "SV1", "C4_FIT_01", "T1").status, std::string("ENROLLED"));
    CHECK_EQ(registerClass(reg, "SV2", "C4_FIT_01", "T2").status, std::string("WAITLISTED"));
    auto afterFill = filterClasses(reg, 2, 4, 2, "FIT");
    CHECK_EQ(afterFill.items[2].class_id, std::string("C2_FIT_01"));
    CHECK_EQ(afterFill.items[3].class_id, std::string("C4_FIT_01"));

    // EC-MC2a.6: openExtraClass appears immediately in MC2(a)
    auto openRes = openExtraClass(reg, "C4_FIT", "C4_FIT_02", "GV New", Schedule{2, 900, 1080}, "R9", 20);
    CHECK_EQ(openRes.status, std::string("CLASS_CREATED"));
    auto afterOpen = filterClasses(reg, 4, 4, 2, "FIT");
    CHECK_EQ(static_cast<int>(afterOpen.items.size()), 2);
    CHECK_EQ(afterOpen.items[0].class_id, std::string("C4_FIT_02"));
    CHECK_EQ(afterOpen.items[0].available_slots, 20);
}

static void testYCDX2SuggestAlternatives() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("DASA230179", "DSA", 3, "FIT"));
    addCourse(reg, makeCourse("MATH101", "Math", 3, "MATH"));
    addCourse(reg, makeCourse("SOLO101", "Single Class", 2, "FIT"));

    addStudent(reg, makeStudent("SV1", "Vinh", 20));
    addStudent(reg, makeStudent("SV2", "Other", 20));
    addStudent(reg, makeStudent("SV3", "Fresh", 20));

    // SV1 enrolled in MATH101_01: Mon 07:00-09:30 [420, 570)
    addClass(reg, makeClass("MATH101_01", "MATH101", "GV", 2, 420, 570, "M1", 10));
    // DSA classes:
    // _01: Mon 07:00-09:30 (overlaps MATH101_01 -> excluded)
    // _02: Mon 09:29-11:00 (overlaps 1 minute [569, 660) -> EC08 excluded!)
    // _03: Mon 09:30-11:30 (adjacent end_1 == start_2 = 570 -> EC08 KEPT!), 5 slots
    // _04: Tue 07:00-09:30 (free, 8 slots -> ranked #1)
    // _05: Tue 10:00-12:00 (free, 5 slots -> ties with _03 -> _03 before _05 by ASCII!)
    // _06: Wed 07:00-09:30 (cap 1, filled by SV2 -> available_slots = 0 -> excluded)
    addClass(reg, makeClass("DASA230179_01", "DASA230179", "GV", 2, 420, 570, "A1", 10));
    addClass(reg, makeClass("DASA230179_02", "DASA230179", "GV", 2, 569, 660, "A2", 10));
    addClass(reg, makeClass("DASA230179_03", "DASA230179", "GV", 2, 570, 690, "A3", 5));
    addClass(reg, makeClass("DASA230179_04", "DASA230179", "GV", 3, 420, 570, "A4", 8));
    addClass(reg, makeClass("DASA230179_05", "DASA230179", "GV", 3, 600, 720, "A5", 5));
    addClass(reg, makeClass("DASA230179_06", "DASA230179", "GV", 4, 420, 570, "A6", 1));
    addClass(reg, makeClass("SOLO101_01", "SOLO101", "GV", 5, 420, 570, "S1", 5));

    registerClass(reg, "SV1", "MATH101_01", "T1");
    registerClass(reg, "SV2", "DASA230179_06", "T2");
    // SV1 waitlisted in SOLO101_01? No, fill SOLO101_01? Waitlisted classes don't conflict.

    // Output 6 error order checks
    CHECK_EQ(suggestAlternatives(reg, "", "DASA230179").status, std::string("INVALID_INPUT"));
    CHECK_EQ(suggestAlternatives(reg, "NOPE", "DASA230179").status, std::string("STUDENT_NOT_FOUND"));
    CHECK_EQ(suggestAlternatives(reg, "SV1", "NOPE").status, std::string("COURSE_NOT_FOUND"));
    CHECK_EQ(suggestAlternatives(reg, "SV1", "DASA230179", "NOPE").status,
             std::string("CLASS_NOT_FOUND"));

    // Standard suggestion for SV1: expects _04 (8), _03 (5), _05 (5)
    auto r1 = suggestAlternatives(reg, "SV1", "DASA230179", "DASA230179_01");
    CHECK_EQ(r1.status, std::string("OK"));
    CHECK_EQ(static_cast<int>(r1.items.size()), 3);
    CHECK_EQ(r1.items[0].class_id, std::string("DASA230179_04"));
    CHECK_EQ(r1.items[1].class_id, std::string("DASA230179_03"));
    CHECK_EQ(r1.items[2].class_id, std::string("DASA230179_05"));

    // exclude_class_id from a DIFFERENT course -> valid, does not error or alter results!
    auto rOtherCourseEx = suggestAlternatives(reg, "SV1", "DASA230179", "SOLO101_01");
    CHECK_EQ(rOtherCourseEx.status, std::string("OK"));
    CHECK_EQ(static_cast<int>(rOtherCourseEx.items.size()), 3);

    // Student switching from ENROLLED class ignores that class's own schedule!
    // Enroll SV3 in DASA230179_01 (Mon 07:00-09:30), then suggest alternatives excluding _01:
    // _02 (Mon 09:29-11:00) overlapped ONLY _01 so it MUST appear when switching from _01!
    CHECK_EQ(registerClass(reg, "SV3", "DASA230179_01", "T3").status, std::string("ENROLLED"));
    auto rSwitch = suggestAlternatives(reg, "SV3", "DASA230179", "DASA230179_01");
    CHECK_EQ(rSwitch.status, std::string("OK"));
    CHECK_EQ(static_cast<int>(rSwitch.items.size()), 4);  // _02 (10), _04 (8), _03 (5), _05 (5)
    CHECK_EQ(rSwitch.items[0].class_id, std::string("DASA230179_02"));

    // EC19: single class in course excluded -> empty OK + message
    auto rEmpty = suggestAlternatives(reg, "SV1", "SOLO101", "SOLO101_01");
    CHECK_EQ(rEmpty.status, std::string("OK"));
    CHECK(rEmpty.items.empty());
    CHECK(!rEmpty.message.empty());
}

int main() {
    testMergeSortMS1toMS4();
    testBinarySearchBounds();
    testMC2aFilterClasses();
    testYCDX2SuggestAlternatives();
    return finishSuite("test_mc2a_yc2");
}
