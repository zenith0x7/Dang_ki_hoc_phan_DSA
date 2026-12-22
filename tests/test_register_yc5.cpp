#include <string>

#include "core/Registry.h"
#include "test_common.h"

using namespace core;
using namespace testutil;

static void testRegisterCoreEdgeCases() {
    Registry reg;
    setConfig(reg, 2, 1, 1);  // k = 2, n = 1

    addCourse(reg, makeCourse("C1", "Course 1", 3, "FIT"));
    addCourse(reg, makeCourse("C2", "Course 2", 3, "FIT"));
    addCourse(reg, makeCourse("C3", "Course 3", 4, "FIT"));

    addStudent(reg, makeStudent("S1", "S1", 6));   // exact limit 6
    addStudent(reg, makeStudent("S2", "S2", 20));
    addStudent(reg, makeStudent("S3", "S3", 20));
    addStudent(reg, makeStudent("S4", "S4", 20));

    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 1));   // cap 1
    addClass(reg, makeClass("C1_02", "C1", "GV", 2, 570, 720, "R2", 5));   // adjacent to C1_01
    addClass(reg, makeClass("C2_01", "C2", "GV", 2, 570, 720, "R3", 5));   // adjacent -> ok (EC08)
    addClass(reg, makeClass("C2_02", "C2", "GV", 2, 569, 720, "R4", 5));   // 1 min overlap (EC08)
    addClass(reg, makeClass("C3_01", "C3", "GV", 4, 420, 570, "R5", 0));   // EC06 cap=0

    // EC04/EC22: S1 grabs last seat of C1_01
    CHECK_EQ(registerClass(reg, "S1", "C1_01", "T1").status, std::string("ENROLLED"));
    // EC09: duplicate same class
    CHECK_EQ(registerClass(reg, "S1", "C1_01", "T2").status, std::string("ALREADY_ENROLLED"));
    CHECK_EQ(registerClass(reg, "S1", "C1_02", "T2").status, std::string("DUPLICATE_COURSE"));

    // EC08: 1-min overlap rejected with YCĐX2 suggestions; adjacent accepted!
    auto tc = registerClass(reg, "S1", "C2_02", "T3");
    CHECK_EQ(tc.status, std::string("TIME_CONFLICT"));
    CHECK_EQ(static_cast<int>(tc.suggestions.size()), 1);
    if (!tc.suggestions.empty()) CHECK_EQ(tc.suggestions[0].class_id, std::string("C2_01"));
    CHECK_EQ(registerClass(reg, "S1", "C2_01", "T4").status, std::string("ENROLLED"));

    // EC07: S1 now at 6/6 credits -> adding C3 (4 cr) -> CREDIT_LIMIT (even before waitlist!)
    CHECK_EQ(registerClass(reg, "S1", "C3_01", "T5").status, std::string("CREDIT_LIMIT"));

    // EC05/EC06: S2, S3, S4 waitlist into full C1_01 (and S2 waitlists cap=0 C3_01)
    auto w1 = registerClass(reg, "S2", "C1_01", "T6");
    CHECK_EQ(w1.status, std::string("WAITLISTED"));
    CHECK_EQ(static_cast<int>(w1.suggestions.size()), 1);
    if (!w1.suggestions.empty()) CHECK_EQ(w1.suggestions[0].class_id, std::string("C1_02"));
    CHECK_EQ(registerClass(reg, "S2", "C1_01", "T6").status, std::string("ALREADY_WAITLISTED"));
    CHECK_EQ(registerClass(reg, "S2", "C3_01", "T6").status, std::string("WAITLISTED"));

    // EC20: total_waitlist(C1) = 2 == k (2) -> WAITLIST_BELOW_THRESHOLD!
    registerClass(reg, "S3", "C1_01", "T7");
    CHECK_EQ(openExtraClass(reg, "C1", "C1_03", "GV", Schedule{5, 420, 570}, "R9", 20).status,
             std::string("WAITLIST_BELOW_THRESHOLD"));
    // One more waitlisted student -> total_waitlist = 3 > k (2) -> CLASS_CREATED!
    registerClass(reg, "S4", "C1_01", "T8");
    CHECK_EQ(openExtraClass(reg, "C1", "C1_03", "GV", Schedule{5, 420, 570}, "R9", 20).status,
             std::string("CLASS_CREATED"));
    // Second extra class hits n = 1 -> ADDED_CLASS_LIMIT_REACHED!
    CHECK_EQ(openExtraClass(reg, "C1", "C1_04", "GV", Schedule{6, 420, 570}, "R10", 20).status,
             std::string("ADDED_CLASS_LIMIT_REACHED"));

    // EC21: cannot reduce capacity below enrolled_count
    CHECK_EQ(updateCapacity(reg, "C1_01", 0, "T9").status, std::string("INVALID_CAPACITY"));

    // EC11: double drop -> NOT_ENROLLED
    CHECK_EQ(dropClass(reg, "S1", "C2_01", "T10").status, std::string("DROPPED"));
    CHECK_EQ(dropClass(reg, "S1", "C2_01", "T11").status, std::string("NOT_ENROLLED"));
}

static void testYCDX5SpecialEnrollAllEdgeCases() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("DSA", "DSA", 3, "FIT"));
    addCourse(reg, makeCourse("MTH", "Math", 3, "MATH"));
    addCourse(reg, makeCourse("PHY", "Physics", 3, "PHYS"));

    addClass(reg, makeClass("DSA_01", "DSA", "GV", 2, 420, 570, "R1", 1));
    addClass(reg, makeClass("DSA_02", "DSA", "GV", 3, 420, 570, "R2", 1));
    addClass(reg, makeClass("MTH_01", "MTH", "GV", 2, 420, 570, "R3", 10));  // overlaps DSA_01
    addClass(reg, makeClass("PHY_01", "PHY", "GV", 5, 420, 570, "R4", 10));

    addStudent(reg, makeStudent("S1", "S1", 20));
    addStudent(reg, makeStudent("S2", "S2", 3));   // max_credits = 3
    addStudent(reg, makeStudent("S3", "S3", 20));
    addStudent(reg, makeStudent("S4", "S4", 20));
    addStudent(reg, makeStudent("S5", "S5", 20));

    registerClass(reg, "S1", "DSA_01", "T1");  // fills DSA_01 (1/1)
    registerClass(reg, "S5", "DSA_02", "T1");  // fills DSA_02 (1/1)
    registerClass(reg, "S2", "DSA_01", "T2");  // S2 waitlists DSA_01 (EC24)
    registerClass(reg, "S3", "DSA_02", "T3");  // S3 waitlists DSA_02 (EC25a -> special into DSA_01!)
    registerClass(reg, "S4", "DSA_01", "T4");  // S4 waitlists DSA_01 behind S2

    // MISSING_REASON
    CHECK_EQ(specialEnroll(reg, "S2", "DSA_01", "   ", "T5").status, std::string("MISSING_REASON"));

    // EC23: dac cach vao lop da day
    // EC24: S2 is waitlisted in DSA_01 -> specialEnroll removes S2 from W[DSA_01], no promotion
    auto sp1 = specialEnroll(reg, "S2", "DSA_01", "Tot nghiep dot 1", "T5");
    CHECK_EQ(sp1.status, std::string("ENROLLED_SPECIAL"));
    CHECK_EQ(sp1.removed_waitlist_class_id, std::string("DSA_01"));
    CHECK_EQ(findClass(reg, "DSA_01").data.enrolled_count, 2);
    CHECK_EQ(findClass(reg, "DSA_01").data.special_count, 1);
    CHECK_EQ(findClass(reg, "DSA_01").data.available_slots, 0);
    CHECK_EQ(waitlistRank(reg, "S4", "DSA_01").rank, 1);

    // EC25a: S3 is waitlisted in DSA_02 -> specialEnroll into DSA_01 removes W[DSA_02]!
    auto sp2 = specialEnroll(reg, "S3", "DSA_01", "Xet tot nghiep", "T6");
    CHECK_EQ(sp2.status, std::string("ENROLLED_SPECIAL"));
    CHECK_EQ(sp2.removed_waitlist_class_id, std::string("DSA_02"));
    CHECK_EQ(findClass(reg, "DSA_02").data.waitlist_count, 0);
    CHECK_EQ(findClass(reg, "DSA_01").data.enrolled_count, 3);
    CHECK_EQ(findClass(reg, "DSA_01").data.special_count, 2);

    // EC25b: S5 already ENROLLED in DSA_02 -> DUPLICATE_COURSE
    CHECK_EQ(specialEnroll(reg, "S5", "DSA_01", "Ly do", "T7").status,
             std::string("DUPLICATE_COURSE"));

    // EC27: S2 enrolled in DSA_01 (Mon 07:00-09:30) -> TIME_CONFLICT with MTH_01
    CHECK_EQ(specialEnroll(reg, "S2", "MTH_01", "Ly do", "T8").status,
             std::string("TIME_CONFLICT"));

    // EC26: S2 has 3/3 credits -> specialEnroll PHY_01 pushes to 6/3; normal enroll blocked
    CHECK_EQ(specialEnroll(reg, "S2", "PHY_01", "Vuot tin chi dac cach", "T9").status,
             std::string("ENROLLED_SPECIAL"));
    CHECK_EQ(findStudent(reg, "S2").data.current_credits, 6);

    // EC28: DSA_01 is 3/1 (max_capacity=1, enrolled=3, special=2, S4 waiting)
    // Drop S2 -> 2/1 -> NO promotion!
    auto d1 = dropClass(reg, "S2", "DSA_01", "T10");
    CHECK_EQ(d1.status, std::string("DROPPED"));
    CHECK(d1.promotion.promoted.empty());
    CHECK_EQ(findClass(reg, "DSA_01").data.special_count, 1);
    // Drop S3 -> 1/1 -> NO promotion!
    auto d2 = dropClass(reg, "S3", "DSA_01", "T11");
    CHECK(d2.promotion.promoted.empty());
    CHECK_EQ(findClass(reg, "DSA_01").data.special_count, 0);
    // Drop S1 -> 0/1 -> real vacancy created -> S4 promoted!
    auto d3 = dropClass(reg, "S1", "DSA_01", "T12");
    CHECK_EQ(static_cast<int>(d3.promotion.promoted.size()), 1);
    CHECK_EQ(d3.promotion.promoted[0].student_id, std::string("S4"));
}

int main() {
    testRegisterCoreEdgeCases();
    testYCDX5SpecialEnrollAllEdgeCases();
    return finishSuite("test_register_yc5");
}
