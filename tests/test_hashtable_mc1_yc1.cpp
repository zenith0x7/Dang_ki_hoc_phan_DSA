#include <string>

#include "core/Registry.h"
#include "dsa/HashTable.h"
#include "test_common.h"

using namespace core;
using namespace testutil;

static void testHashTableOperations() {
    dsa::HashTable<int> ht;
    CHECK(ht.empty());

    const int N = 2000;
    for (int i = 0; i < N; ++i) {
        std::string key = "DASA230179_" + std::to_string(i);
        CHECK(ht.insertOrAssign(key, i * 10));
    }
    CHECK_EQ(static_cast<int>(ht.size()), N);
    CHECK(ht.loadFactor() <= 0.75);

    for (int i = 0; i < N; ++i) {
        std::string key = "DASA230179_" + std::to_string(i);
        int* val = ht.find(key);
        CHECK(val != nullptr);
        if (val) CHECK_EQ(*val, i * 10);
    }

    // Update existing key
    CHECK(!ht.insertOrAssign("DASA230179_42", 9999));
    CHECK_EQ(*ht.find("DASA230179_42"), 9999);

    // Erase half and verify remaining
    for (int i = 0; i < N; i += 2) {
        CHECK(ht.erase("DASA230179_" + std::to_string(i)));
    }
    CHECK_EQ(static_cast<int>(ht.size()), N / 2);
    CHECK(!ht.erase("NON_EXISTENT"));
    for (int i = 0; i < N; ++i) {
        std::string key = "DASA230179_" + std::to_string(i);
        if (i % 2 == 0) {
            CHECK(!ht.contains(key));
        } else {
            CHECK(ht.contains(key));
        }
    }
}

static void testMC1LookupAndEdgeCases() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    CHECK(addCourse(reg, makeCourse("DASA230179", "Cau truc du lieu", 3, "FIT")));
    CHECK(addStudent(reg, makeStudent("25162136", "Le Hoang Vinh", 20)));
    CHECK(addClass(reg, makeClass("DASA230179_01", "DASA230179", "T-Bao", 2, 420, 570, "A5", 40)));

    // EC01/EC02: empty/whitespace -> INVALID_INPUT
    CHECK_EQ(findClass(reg, "").status, std::string("INVALID_INPUT"));
    CHECK_EQ(findClass(reg, "   \t ").status, std::string("INVALID_INPUT"));
    CHECK_EQ(findStudent(reg, "   ").status, std::string("INVALID_INPUT"));

    // Internal whitespace -> NOT_FOUND
    CHECK_EQ(findClass(reg, "DASA 230179_01").status, std::string("NOT_FOUND"));
    CHECK_EQ(findStudent(reg, "2516 2136").status, std::string("NOT_FOUND"));

    // CH-ID case & trim normalization
    auto cRes = findClass(reg, "  dasa230179_01  ");
    CHECK_EQ(cRes.status, std::string("FOUND"));
    CHECK_EQ(cRes.data.class_id, std::string("DASA230179_01"));
    CHECK_EQ(cRes.data.available_slots, 40);

    auto sRes = findStudent(reg, " 25162136 ");
    CHECK_EQ(sRes.status, std::string("FOUND"));
    CHECK_EQ(sRes.data.student_id, std::string("25162136"));

    // EC-MC1.6: separate keyspaces
    CHECK_EQ(findStudent(reg, "DASA230179_01").status, std::string("NOT_FOUND"));
    CHECK_EQ(findClass(reg, "25162136").status, std::string("NOT_FOUND"));
}

static void testYCDX1TransferAtomicAndEdgeCases() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    CHECK(addCourse(reg, makeCourse("DSA101", "DSA", 3, "FIT")));
    CHECK(addCourse(reg, makeCourse("MTH101", "Math", 3, "MATH")));
    CHECK(addStudent(reg, makeStudent("SV1", "A", 3)));  // tight credit limit = 3
    CHECK(addStudent(reg, makeStudent("SV2", "B", 15)));
    CHECK(addStudent(reg, makeStudent("SV3", "C", 15)));

    // C1: Mon 07:00-09:30, cap 1
    // C2: Mon 08:00-10:30 (overlaps ONLY with C1 -> EC18 valid!), cap 2
    // C3: Mon 13:00-15:30, cap 1 (will be full)
    // C4: Tue 07:00-09:30, cap 2 (available alternative)
    // M1: Tue 07:00-09:30 (different course, overlaps C4)
    CHECK(addClass(reg, makeClass("DSA101_01", "DSA101", "GV1", 2, 420, 570, "R1", 1)));
    CHECK(addClass(reg, makeClass("DSA101_02", "DSA101", "GV2", 2, 480, 630, "R2", 2)));
    CHECK(addClass(reg, makeClass("DSA101_03", "DSA101", "GV3", 2, 780, 930, "R3", 1)));
    CHECK(addClass(reg, makeClass("DSA101_04", "DSA101", "GV4", 3, 420, 570, "R4", 2)));
    CHECK(addClass(reg, makeClass("MTH101_01", "MTH101", "GV5", 3, 420, 570, "R5", 5)));

    // EC18: SAME_CLASS must be checked BEFORE NOT_ENROLLED
    CHECK_EQ(transferClass(reg, "SV1", "DSA101_01", "DSA101_01", "T1").status,
             std::string("SAME_CLASS"));
    CHECK_EQ(transferClass(reg, "SV1", "DSA101_01", "DSA101_02", "T1").status,
             std::string("NOT_ENROLLED"));

    // Enroll SV1 into DSA101_01 (fills cap 1), SV2 waitlists DSA101_01, SV3 fills DSA101_03
    CHECK_EQ(registerClass(reg, "SV1", "DSA101_01", "T1").status, std::string("ENROLLED"));
    CHECK_EQ(registerClass(reg, "SV2", "DSA101_01", "T2").status, std::string("WAITLISTED"));
    CHECK_EQ(registerClass(reg, "SV3", "DSA101_03", "T3").status, std::string("ENROLLED"));

    // DIFFERENT_COURSE
    CHECK_EQ(transferClass(reg, "SV1", "DSA101_01", "MTH101_01", "T4").status,
             std::string("DIFFERENT_COURSE"));

    // CLASS_FULL keeps old slot and returns YCĐX2 suggestions
    auto fullRes = transferClass(reg, "SV1", "DSA101_01", "DSA101_03", "T5");
    CHECK_EQ(fullRes.status, std::string("CLASS_FULL"));
    CHECK(fullRes.suggestions.size() == 2);  // DSA101_02 and DSA101_04
    CHECK_EQ(findClass(reg, "DSA101_01").data.enrolled_count, 1);

    // Special-enroll SV1 into MTH101_01 (now SV1 has 6/3 credits -> exceeds max_credits! EC26)
    CHECK_EQ(specialEnroll(reg, "SV1", "MTH101_01", "Nam cuoi", "T6").status,
             std::string("ENROLLED_SPECIAL"));

    // TIME_CONFLICT with MTH101_01 when transferring to DSA101_04 -> rejected + suggestions
    auto tcRes = transferClass(reg, "SV1", "DSA101_01", "DSA101_04", "T7");
    CHECK_EQ(tcRes.status, std::string("TIME_CONFLICT"));
    CHECK_EQ(tcRes.conflict_class_id, std::string("MTH101_01"));
    CHECK(tcRes.suggestions.size() == 1);  // Only DSA101_02 fits!
    if (!tcRes.suggestions.empty()) CHECK_EQ(tcRes.suggestions[0].class_id, std::string("DSA101_02"));

    // Transfer to DSA101_02: overlaps ONLY old_class_id (EC18) AND student exceeds max_credits
    // (EC26) -> MUST SUCCEED and promote SV2 on old class DSA101_01!
    auto okRes = transferClass(reg, "SV1", "DSA101_01", "DSA101_02", "T8");
    CHECK_EQ(okRes.status, std::string("TRANSFERRED"));
    CHECK_EQ(static_cast<int>(okRes.promotion.promoted.size()), 1);
    CHECK_EQ(okRes.promotion.promoted[0].student_id, std::string("SV2"));
    CHECK_EQ(findStudent(reg, "SV1").data.current_credits, 6);

    // Verify SPECIAL flag travels with transfer + EC28 (no promotion when 2/1 -> 1/1)
    CHECK(addClass(reg, makeClass("MTH101_02", "MTH101", "GV6", 4, 420, 570, "R6", 2)));
    auto spMove = transferClass(reg, "SV1", "MTH101_01", "MTH101_02", "T9");
    CHECK_EQ(spMove.status, std::string("TRANSFERRED"));
    CHECK_EQ(findClass(reg, "MTH101_01").data.special_count, 0);
    CHECK_EQ(findClass(reg, "MTH101_02").data.special_count, 1);
}

int main() {
    testHashTableOperations();
    testMC1LookupAndEdgeCases();
    testYCDX1TransferAtomicAndEdgeCases();
    return finishSuite("test_hashtable_mc1_yc1");
}
