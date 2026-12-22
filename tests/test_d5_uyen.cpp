#include <iostream>
#include <string>
#include <vector>

#include "core/Registry.h"
#include "dsa/Waitlist.h"
#include "test_common.h"

using namespace std;
using namespace dsa;
using namespace core;
using namespace testutil;

void testWL03ManySeeds() {
    int boSo[3] = {1, 42, 2026};

    for (int s = 0; s < 3; s++) {
        int hat = boSo[s];
        Waitlist wl;
        vector<string> doiChieu;
        long long seq = 1;
        int buocLoi = -1;

        for (int b = 0; b < 1500; b++) {
            int op = (b * 37 + hat * 13) % 100;
            bool ok = true;

            if (op < 50 || doiChieu.empty()) {
                string id = "S" + to_string(seq);
                ok = wl.wlPushBack(id, seq, "T");
                seq++;
                doiChieu.push_back(id);
            } else if (op < 70) {
                WaitListEntry dau;
                ok = wl.wlPopFront(dau) && (dau.student_id == doiChieu[0]);
                doiChieu.erase(doiChieu.begin());
            } else {
                int pos = (b * 19 + hat) % (int)doiChieu.size();
                ok = wl.wlRemove(doiChieu[pos]);
                doiChieu.erase(doiChieu.begin() + pos);
            }

            vector<WaitListEntry> ds = wl.wlToVector();
            if (!ok || ds.size() != doiChieu.size() || !wl.wlCheck()) {
                buocLoi = b;
                break;
            }
            for (size_t i = 0; i < ds.size(); i++) {
                if (ds[i].student_id != doiChieu[i]) {
                    buocLoi = b;
                    break;
                }
            }
            if (buocLoi >= 0) break;
        }

        CHECK_EQ(buocLoi, -1);
    }
}

void testWaitlistEdges() {
    Waitlist wl;
    WaitListEntry e;

    CHECK(!wl.wlPopFront(e));
    CHECK(!wl.wlRemove("X"));
    CHECK_EQ(wl.wlRank("X"), 0);

    CHECK(wl.wlPushBack("A", 1, "T"));
    CHECK(!wl.wlPushBack("A", 2, "T"));
    CHECK(wl.wlPushBack("B", 2, "T"));
    CHECK(wl.wlPushBack("C", 3, "T"));

    CHECK(wl.wlRemove("B"));
    CHECK_EQ(wl.wlRank("C"), 2);

    CHECK(wl.wlRemove("C"));
    CHECK(wl.wlRemove("A"));
    CHECK(wl.empty());
    CHECK(wl.wlCheck());

    CHECK(wl.wlPushBack("D", 4, "T"));
    CHECK_EQ(wl.wlRank("D"), 1);
    CHECK(wl.wlCheck());
}

void testModelBoundaries() {
    Schedule ca1;
    ca1.day = 2;
    ca1.start_minute = 420;
    ca1.end_minute = 570;

    Schedule caNoiTiep;
    caNoiTiep.day = 2;
    caNoiTiep.start_minute = 570;
    caNoiTiep.end_minute = 720;

    Schedule caTrung1Phut;
    caTrung1Phut.day = 2;
    caTrung1Phut.start_minute = 569;
    caTrung1Phut.end_minute = 720;

    Schedule caKhacNgay;
    caKhacNgay.day = 3;
    caKhacNgay.start_minute = 420;
    caKhacNgay.end_minute = 570;

    CHECK(!ca1.overlaps(caNoiTiep));
    CHECK(!caNoiTiep.overlaps(ca1));
    CHECK(ca1.overlaps(caTrung1Phut));
    CHECK(!ca1.overlaps(caKhacNgay));

    ClassSection lopDacCach;
    lopDacCach.max_capacity = 40;
    lopDacCach.enrolled_count = 42;
    CHECK_EQ(lopDacCach.availableSlots(), 0);
}

void testSkipInvalidCandidateAndPromoteNext() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("DSA", "CTDL", 3, "FIT"));
    addCourse(reg, makeCourse("MTH", "Toan", 3, "MATH"));
    addCourse(reg, makeCourse("BIG", "Do an", 4, "FIT"));

    addClass(reg, makeClass("DSA_01", "DSA", "GV", 2, 420, 570, "R1", 1));
    addClass(reg, makeClass("MTH_01", "MTH", "GV", 2, 420, 570, "R2", 5));
    addClass(reg, makeClass("BIG_01", "BIG", "GV", 4, 420, 570, "R3", 5));

    addStudent(reg, makeStudent("SV0", "Dang hoc", 20));
    addStudent(reg, makeStudent("SV1", "Bi trung gio", 20));
    addStudent(reg, makeStudent("SV2", "Bi vuot tin chi", 6));
    addStudent(reg, makeStudent("SV3", "Du dieu kien", 20));
    addStudent(reg, makeStudent("SV4", "Cuoi hang", 20));

    registerClass(reg, "SV0", "DSA_01", "T0");
    registerClass(reg, "SV1", "DSA_01", "T1");
    registerClass(reg, "SV2", "DSA_01", "T1");
    registerClass(reg, "SV3", "DSA_01", "T1");
    registerClass(reg, "SV4", "DSA_01", "T1");

    registerClass(reg, "SV1", "MTH_01", "T2");
    registerClass(reg, "SV2", "BIG_01", "T2");

    OpResult huy1 = dropClass(reg, "SV0", "DSA_01", "T3");
    CHECK_EQ(huy1.status, string("DROPPED"));
    CHECK_EQ((int)huy1.promotion.evicted.size(), 2);
    CHECK_EQ(huy1.promotion.evicted[0].student_id, string("SV1"));
    CHECK_EQ(huy1.promotion.evicted[1].student_id, string("SV2"));
    CHECK_EQ((int)huy1.promotion.promoted.size(), 1);
    CHECK_EQ(huy1.promotion.promoted[0].student_id, string("SV3"));

    registerClass(reg, "SV4", "MTH_01", "T4");
    OpResult huy2 = dropClass(reg, "SV3", "DSA_01", "T5");
    CHECK(huy2.promotion.promoted.empty());
    CHECK_EQ((int)huy2.promotion.evicted.size(), 1);
    CHECK(huy2.promotion.waitlist_empty);
}

void testRejoinGoesToTailAndIndependentWaitlists() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("C1", "Mon 1", 3, "FIT"));
    addCourse(reg, makeCourse("C2", "Mon 2", 3, "FIT"));
    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 0));
    addClass(reg, makeClass("C2_01", "C2", "GV", 3, 420, 570, "R2", 0));

    addStudent(reg, makeStudent("SV1", "An", 20));
    addStudent(reg, makeStudent("SV2", "Binh", 20));
    addStudent(reg, makeStudent("SV3", "Chi", 20));

    registerClass(reg, "SV1", "C1_01", "T1");
    registerClass(reg, "SV2", "C1_01", "T2");
    registerClass(reg, "SV3", "C1_01", "T3");
    registerClass(reg, "SV1", "C2_01", "T1");
    registerClass(reg, "SV2", "C2_01", "T2");

    CHECK_EQ(withdrawWaitlist(reg, "SV1", "C1_01").status, string("LEFT_WAITLIST"));
    CHECK_EQ(registerClass(reg, "SV1", "C1_01", "T4").status, string("WAITLISTED"));
    CHECK_EQ(waitlistRank(reg, "SV2", "C1_01").rank, 1);
    CHECK_EQ(waitlistRank(reg, "SV3", "C1_01").rank, 2);
    CHECK_EQ(waitlistRank(reg, "SV1", "C1_01").rank, 3);
    CHECK_EQ(waitlistRank(reg, "SV1", "C2_01").rank, 1);
    CHECK_EQ(waitlistRank(reg, "SV2", "C2_01").rank, 2);
}

int main() {
    cout << "[1] Waitlist doi chieu mang vector (WL03)\n";
    testWL03ManySeeds();
    cout << "[2] Hang cho rong, chan trung va rut dau/giua/cuoi (EC15)\n";
    testWaitlistEdges();
    cout << "[3] Ca hoc noi tiep (EC08) va lop vuot si so (EC28)\n";
    testModelBoundaries();
    cout << "[4] Bo qua ung vien khong hop le khi don cho (EC13, EC31)\n";
    testSkipInvalidCandidateAndPromoteNext();
    cout << "[5] Rut cho dang ky lai xuong cuoi hang va 2 lop doc lap\n";
    testRejoinGoesToTailAndIndependentWaitlists();
    return finishSuite("test_d5_uyen");
}
