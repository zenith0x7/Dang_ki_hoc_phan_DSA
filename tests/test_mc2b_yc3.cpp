#include <random>
#include <string>
#include <vector>

#include "core/Registry.h"
#include "dsa/Waitlist.h"
#include "test_common.h"

using namespace core;
using namespace testutil;

// WL03: Randomized differential stress test of Waitlist against a plain vector oracle.
static void testWaitlistWL03Differential() {
    dsa::Waitlist wl;
    std::vector<dsa::WaitListEntry> oracle;
    std::mt19937 rng(25162134);

    int64_t nextSeq = 1;
    int studentCounter = 1;

    for (int step = 0; step < 3000; ++step) {
        int op = rng() % 100;
        if (op < 45 || oracle.empty()) {
            // Push back
            std::string sid = "SV" + std::to_string(studentCounter++);
            int64_t seq = nextSeq++;
            CHECK(wl.wlPushBack(sid, seq, "2026-12-20T08:00:00"));
            oracle.push_back(dsa::WaitListEntry{sid, seq, "2026-12-20T08:00:00"});
        } else if (op < 65) {
            // Pop front
            dsa::WaitListEntry got;
            CHECK(wl.wlPopFront(got));
            CHECK_EQ(got.student_id, oracle.front().student_id);
            CHECK_EQ(got.seq_no, oracle.front().seq_no);
            oracle.erase(oracle.begin());
        } else if (op < 85) {
            // Arbitrary middle/head/tail remove
            std::size_t idx = rng() % oracle.size();
            std::string target = oracle[idx].student_id;
            dsa::WaitListEntry removed;
            CHECK(wl.wlRemove(target, &removed));
            CHECK_EQ(removed.student_id, target);
            CHECK_EQ(removed.seq_no, oracle[idx].seq_no);
            oracle.erase(oracle.begin() + static_cast<std::ptrdiff_t>(idx));
        } else {
            // Rank check on random existing + non-existing student
            std::size_t idx = rng() % oracle.size();
            CHECK_EQ(wl.wlRank(oracle[idx].student_id), static_cast<int>(idx) + 1);
            CHECK_EQ(wl.wlRank("NON_EXISTENT"), 0);
        }

        CHECK_EQ(wl.size(), static_cast<int>(oracle.size()));
        std::string err;
        bool ok = wl.wlCheck(&err);
        if (!ok) {
            std::cerr << "wlCheck failed at step " << step << ": " << err << "\n";
        }
        CHECK(ok);
    }
}

static void testMC2bAutoEvictAndSameTimestamp() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("DSA", "DSA", 3, "FIT"));
    addCourse(reg, makeCourse("CON", "Conflict Course", 3, "FIT"));
    addCourse(reg, makeCourse("BIG", "Big Credits", 4, "FIT"));

    // SV_Z (lexicographically larger ID!) enters waitlist BEFORE SV_A at the EXACT same timestamp
    addStudent(reg, makeStudent("SV_HOLD", "Holder", 20));
    addStudent(reg, makeStudent("SV_BAD_TIME", "BadTime", 20));
    addStudent(reg, makeStudent("SV_BAD_CR", "BadCredits", 6));
    addStudent(reg, makeStudent("SV_Z", "Zed", 20));
    addStudent(reg, makeStudent("SV_A", "Alice", 20));

    addClass(reg, makeClass("DSA_01", "DSA", "GV", 2, 420, 570, "R1", 1));
    addClass(reg, makeClass("CON_01", "CON", "GV", 2, 420, 570, "R2", 10));
    addClass(reg, makeClass("BIG_01", "BIG", "GV", 4, 420, 570, "R3", 10));

    CHECK_EQ(registerClass(reg, "SV_HOLD", "DSA_01", "T0").status, std::string("ENROLLED"));
    // Waitlist order: SV_BAD_TIME (seq 1), SV_BAD_CR (seq 2), SV_Z (seq 3), SV_A (seq 4)
    CHECK_EQ(registerClass(reg, "SV_BAD_TIME", "DSA_01", "T1").status, std::string("WAITLISTED"));
    CHECK_EQ(registerClass(reg, "SV_BAD_CR", "DSA_01", "T1").status, std::string("WAITLISTED"));
    CHECK_EQ(registerClass(reg, "SV_Z", "DSA_01", "T1").status, std::string("WAITLISTED"));
    CHECK_EQ(registerClass(reg, "SV_A", "DSA_01", "T1").status, std::string("WAITLISTED"));

    // Now SV_BAD_TIME enrolls in conflicting CON_01; SV_BAD_CR enrolls in BIG_01 (4/6 -> +3 > 6)
    CHECK_EQ(registerClass(reg, "SV_BAD_TIME", "CON_01", "T2").status, std::string("ENROLLED"));
    CHECK_EQ(registerClass(reg, "SV_BAD_CR", "BIG_01", "T2").status, std::string("ENROLLED"));

    // Drop SV_HOLD -> Auto-Evict SV_BAD_TIME (TIME_CONFLICT) and SV_BAD_CR (CREDIT_LIMIT),
    // then promote SV_Z (seq 3 < seq 4 despite "SV_Z" > "SV_A" -> EC14!)
    auto dropRes = dropClass(reg, "SV_HOLD", "DSA_01", "T3");
    CHECK_EQ(dropRes.status, std::string("DROPPED"));
    CHECK_EQ(static_cast<int>(dropRes.promotion.evicted.size()), 2);
    CHECK_EQ(dropRes.promotion.evicted[0].reason, std::string("TIME_CONFLICT"));
    CHECK_EQ(dropRes.promotion.evicted[0].conflict_class_id, std::string("CON_01"));
    CHECK_EQ(dropRes.promotion.evicted[1].reason, std::string("CREDIT_LIMIT"));
    CHECK_EQ(static_cast<int>(dropRes.promotion.promoted.size()), 1);
    CHECK_EQ(dropRes.promotion.promoted[0].student_id, std::string("SV_Z"));
    CHECK(!dropRes.promotion.waitlist_empty);

    // Increase capacity 1 -> 3 (creates 2 vacancies, only SV_A left -> promotes SV_A + WAITLIST_EMPTY)
    auto capRes = updateCapacity(reg, "DSA_01", 3, "T4");
    CHECK_EQ(capRes.status, std::string("CAPACITY_UPDATED"));
    CHECK_EQ(static_cast<int>(capRes.promotion.promoted.size()), 1);
    CHECK_EQ(capRes.promotion.promoted[0].student_id, std::string("SV_A"));
    CHECK(capRes.promotion.waitlist_empty);

    // EC12: drop when waitlist is empty -> WAITLIST_EMPTY, no one promoted
    auto dropEmpty = dropClass(reg, "SV_A", "DSA_01", "T5");
    CHECK_EQ(dropEmpty.status, std::string("DROPPED"));
    CHECK(dropEmpty.promotion.promoted.empty());
    CHECK(dropEmpty.promotion.waitlist_empty);
}

static void testYCDX3RankWithdrawAndGlobalSeqGap() {
    Registry reg;
    setConfig(reg, 2, 2, 1001);
    addCourse(reg, makeCourse("C1", "Course 1", 3, "FIT"));
    addCourse(reg, makeCourse("C2", "Course 2", 3, "FIT"));
    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 0));
    addClass(reg, makeClass("C2_01", "C2", "GV", 3, 420, 570, "R2", 0));

    for (int i = 1; i <= 5; ++i) {
        addStudent(reg, makeStudent("S" + std::to_string(i), "Student", 20));
    }

    // Interleave C1 and C2 to create global seq_no gaps (D3 6.1b proof!)
    registerClass(reg, "S1", "C1_01", "T1");  // seq 1001
    registerClass(reg, "S2", "C2_01", "T2");  // seq 1002 (other class!)
    registerClass(reg, "S3", "C1_01", "T3");  // seq 1003
    registerClass(reg, "S4", "C1_01", "T4");  // seq 1004
    registerClass(reg, "S5", "C1_01", "T5");  // seq 1005

    auto rk = waitlistRank(reg, "S5", "C1_01");
    CHECK_EQ(rk.status, std::string("RANK"));
    CHECK_EQ(rk.rank, 4);  // NOT 1005 - 1001 + 1 = 5!
    CHECK_EQ(rk.waitlist_total, 4);

    // EC15: withdraw middle (S3), head (S1), tail (S5)
    CHECK_EQ(withdrawWaitlist(reg, "S3", "C1_01").status, std::string("LEFT_WAITLIST"));
    CHECK_EQ(waitlistRank(reg, "S4", "C1_01").rank, 2);
    CHECK_EQ(waitlistRank(reg, "S5", "C1_01").rank, 3);
    CHECK_EQ(findClass(reg, "C1_01").data.enrolled_count, 0);

    // EC10: S3 re-registers at SAME timestamp -> gets new seq_no at tail!
    auto reReg = registerClass(reg, "S3", "C1_01", "T3");
    CHECK_EQ(reReg.status, std::string("WAITLISTED"));
    CHECK(reReg.seq_no > 1005);
    CHECK_EQ(waitlistRank(reg, "S3", "C1_01").rank, 4);

    // EC16: non-waitlisted student -> NOT_WAITLISTED
    CHECK_EQ(waitlistRank(reg, "S2", "C1_01").status, std::string("NOT_WAITLISTED"));
    CHECK_EQ(withdrawWaitlist(reg, "S2", "C1_01").status, std::string("NOT_WAITLISTED"));
}

static void testEC31AllCandidatesInvalid() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("C1", "C1", 3, "FIT"));
    addCourse(reg, makeCourse("C2", "C2", 3, "FIT"));
    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 1));
    addClass(reg, makeClass("C2_01", "C2", "GV", 2, 420, 570, "R2", 10));

    addStudent(reg, makeStudent("S0", "S0", 20));
    addStudent(reg, makeStudent("S1", "S1", 20));
    addStudent(reg, makeStudent("S2", "S2", 20));

    registerClass(reg, "S0", "C1_01", "T1");
    registerClass(reg, "S1", "C1_01", "T2");
    registerClass(reg, "S2", "C1_01", "T3");
    // Both waitlisted students now enroll in conflicting C2_01
    registerClass(reg, "S1", "C2_01", "T4");
    registerClass(reg, "S2", "C2_01", "T5");

    auto res = dropClass(reg, "S0", "C1_01", "T6");
    CHECK_EQ(res.status, std::string("DROPPED"));
    CHECK(res.promotion.promoted.empty());
    CHECK_EQ(static_cast<int>(res.promotion.evicted.size()), 2);
    CHECK(res.promotion.waitlist_empty);
    CHECK_EQ(findClass(reg, "C1_01").data.enrolled_count, 0);
    CHECK_EQ(findClass(reg, "C1_01").data.waitlist_count, 0);
}

int main() {
    testWaitlistWL03Differential();
    testMC2bAutoEvictAndSameTimestamp();
    testYCDX3RankWithdrawAndGlobalSeqGap();
    testEC31AllCandidatesInvalid();
    return finishSuite("test_mc2b_yc3");
}
