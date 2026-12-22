#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "core/Registry.h"
#include "dsa/Algorithms.h"
#include "test_common.h"

using namespace std;
using namespace dsa;
using namespace core;
using namespace testutil;

struct CapSo {
    int khoa;
    char nhan;
};

CapSo taoCap(int k, char c) {
    CapSo p;
    p.khoa = k;
    p.nhan = c;
    return p;
}

bool nhoHonTheoKhoa(const CapSo& a, const CapSo& b) {
    return a.khoa < b.khoa;
}

bool nhoHonSoNguyen(int a, int b) {
    return a < b;
}

bool nhoHonChuoi(const string& a, const string& b) {
    return a < b;
}

bool phanTuNhoHonMoc(int phanTu, int moc) {
    return phanTu < moc;
}

bool mocNhoHonPhanTu(int moc, int phanTu) {
    return moc < phanTu;
}

bool dungThuTuMC2a(const ClassView& a, const ClassView& b) {
    if (a.available_slots != b.available_slots) {
        return a.available_slots > b.available_slots;
    }
    return a.class_id < b.class_id;
}

void testStabilityAndSmallInputs() {
    vector<CapSo> ds;
    ds.push_back(taoCap(2, 'A'));
    ds.push_back(taoCap(1, 'B'));
    ds.push_back(taoCap(2, 'C'));
    ds.push_back(taoCap(1, 'D'));

    mergeSort(ds, nhoHonTheoKhoa);

    string ketQua = "";
    for (size_t i = 0; i < ds.size(); i++) {
        ketQua += ds[i].nhan;
    }
    // Cung khoa thi phan tu dung truoc van phai o truoc -> BDAC
    CHECK_EQ(ketQua, string("BDAC"));

    vector<CapSo> a;
    for (int i = 0; i < 200; i++) {
        a.push_back(taoCap((i * 7 + 3) % 5, (char)(i % 100)));
    }
    vector<CapSo> b = a;
    stable_sort(b.begin(), b.end(), nhoHonTheoKhoa);
    mergeSort(a, nhoHonTheoKhoa);

    bool giongNhau = true;
    for (size_t i = 0; i < a.size(); i++) {
        if (a[i].khoa != b[i].khoa || a[i].nhan != b[i].nhan) {
            giongNhau = false;
        }
    }
    CHECK(giongNhau);

    vector<int> rong;
    vector<int> mot;
    mot.push_back(7);
    mergeSort(rong, nhoHonSoNguyen);
    mergeSort(mot, nhoHonSoNguyen);
    CHECK(rong.empty());
    CHECK_EQ(mot[0], 7);

    // Kiem tra template dung duoc cho vector<string>
    vector<string> dsMa;
    dsMa.push_back("DASA_03");
    dsMa.push_back("DASA_01");
    dsMa.push_back("DASA_02");
    mergeSort(dsMa, nhoHonChuoi);
    CHECK_EQ(dsMa[0], string("DASA_01"));
    CHECK_EQ(dsMa[2], string("DASA_03"));
}

void testRandomAgainstStdAndBounds() {
    int saiSort = 0;
    int saiBien = 0;

    for (int v = 1; v <= 100; v++) {
        vector<int> a;
        int n = v % 40;
        for (int i = 0; i < n; i++) {
            a.push_back((v * 13 + i * 7) % 10);
        }

        vector<int> chuan = a;
        sort(chuan.begin(), chuan.end());
        mergeSort(a, nhoHonSoNguyen);
        if (a != chuan) saiSort++;

        for (int x = -1; x <= 10; x++) {
            size_t l1 = lowerBound(a, x, phanTuNhoHonMoc);
            size_t r1 = upperBound(a, x, mocNhoHonPhanTu);
            size_t l2 = lower_bound(a.begin(), a.end(), x) - a.begin();
            size_t r2 = upper_bound(a.begin(), a.end(), x) - a.begin();
            if (l1 != l2 || r1 != r2) saiBien++;
        }
    }

    CHECK_EQ(saiSort, 0);
    CHECK_EQ(saiBien, 0);
}

void testFilterAgainstBruteForce() {
    Registry reg;
    setConfig(reg, 2, 2, 1);

    for (int i = 0; i < 10; i++) {
        string maMon = "MON" + to_string(i);
        string khoa = (i % 2 == 0) ? "FIT" : "MATH";
        addCourse(reg, makeCourse(maMon, "Mon hoc", 1 + (i % 4), khoa));
    }

    for (int i = 0; i < 60; i++) {
        string maLop = "LOP" + to_string(100 + i);
        string maMon = "MON" + to_string(i % 10);
        addClass(reg, makeClass(maLop, maMon, "GV", 2 + (i % 7), 420, 570, "P1", (i * 3) % 10));
    }

    int lech = 0;
    for (int thu = 2; thu <= 8; thu++) {
        for (int lo = 1; lo <= 4; lo++) {
            for (int hi = lo; hi <= 4; hi++) {
                vector<ClassView> thuCong;
                for (size_t i = 0; i < reg.classes.size(); i++) {
                    ClassView cv = findClass(reg, reg.classes[i].class_id).data;
                    if (cv.schedule.day == thu && cv.credits >= lo && cv.credits <= hi) {
                        thuCong.push_back(cv);
                    }
                }
                sort(thuCong.begin(), thuCong.end(), dungThuTuMC2a);

                FilterResult kq = filterClasses(reg, lo, hi, thu);
                if (kq.items.size() != thuCong.size()) {
                    lech++;
                    continue;
                }
                for (size_t i = 0; i < thuCong.size(); i++) {
                    if (kq.items[i].class_id != thuCong[i].class_id) {
                        lech++;
                        break;
                    }
                }
            }
        }
    }

    CHECK_EQ(lech, 0);
}

void testSuggestAllFullEC19() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("C1", "Cau truc du lieu", 3, "FIT"));
    addStudent(reg, makeStudent("SV1", "Vinh", 20));

    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 0));
    addClass(reg, makeClass("C1_02", "C1", "GV", 3, 420, 570, "R2", 0));

    SuggestAlternativesResult kq = suggestAlternatives(reg, "SV1", "C1");
    CHECK_EQ(kq.status, string("OK"));
    CHECK(kq.items.empty());
    CHECK(!kq.message.empty());
}

void testSingleCreditDeptAndWaitlistNoConflict() {
    Registry reg;
    setConfig(reg, 0, 2, 1);
    addCourse(reg, makeCourse("DSA", "CTDL", 3, "FIT"));
    addCourse(reg, makeCourse("PRG", "Lap trinh", 4, "FIT"));
    addStudent(reg, makeStudent("SV1", "An", 20));
    addStudent(reg, makeStudent("SV2", "Vinh", 20));

    addClass(reg, makeClass("PRG_01", "PRG", "GV", 2, 420, 570, "A1", 1));
    addClass(reg, makeClass("DSA_01", "DSA", "GV", 2, 420, 570, "A2", 5));
    addClass(reg, makeClass("DSA_02", "DSA", "GV", 2, 480, 600, "A3", 8));

    CHECK_EQ(registerClass(reg, "SV1", "PRG_01", "T1").status, string("ENROLLED"));
    CHECK_EQ(registerClass(reg, "SV2", "PRG_01", "T2").status, string("WAITLISTED"));

    FilterResult loc = filterClasses(reg, 3, 3, 2, " fit ");
    CHECK_EQ(loc.status, string("OK"));
    CHECK_EQ((int)loc.items.size(), 2);
    CHECK_EQ(loc.items[0].class_id, string("DSA_02"));

    Schedule caChieu;
    caChieu.day = 2;
    caChieu.start_minute = 780;
    caChieu.end_minute = 930;
    CHECK_EQ(openExtraClass(reg, "PRG", "PRG_02", "GV2", caChieu, "A4", 30).status, string("CLASS_CREATED"));
    CHECK_EQ((int)filterClasses(reg, 4, 4, 2, "FIT").items.size(), 2);

    // SV2 doi ca tu DSA_01: tam bo qua lich DSA_01 va khong tinh xung dot voi lop dang WAITLISTED
    CHECK_EQ(registerClass(reg, "SV2", "DSA_01", "T3").status, string("ENROLLED"));
    SuggestAlternativesResult doiCa = suggestAlternatives(reg, "SV2", "DSA", "DSA_01");
    CHECK_EQ(doiCa.status, string("OK"));
    CHECK_EQ((int)doiCa.items.size(), 1);
    CHECK_EQ(doiCa.items[0].class_id, string("DSA_02"));
}

int main() {
    cout << "[1] MergeSort on dinh, mang rong/1 phan tu va kieu string\n";
    testStabilityAndSmallInputs();
    cout << "[2] MergeSort va lowerBound/upperBound doi chieu thu vien\n";
    testRandomAgainstStdAndBounds();
    cout << "[3] MC2(a) loc lop doi chieu duyet tuan tu\n";
    testFilterAgainstBruteForce();
    cout << "[4] YCDX2 goi y khi tat ca lop deu day (EC19)\n";
    testSuggestAllFullEC19();
    cout << "[5] Loc 1 muc tin chi, mo lop moi va YCDX2 doi ca\n";
    testSingleCreditDeptAndWaitlistNoConflict();
    return finishSuite("test_d5_vinh");
}
