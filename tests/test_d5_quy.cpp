#include <iostream>
#include <string>
#include <vector>

#include "core/Registry.h"
#include "dsa/HashTable.h"
#include "test_common.h"

using namespace std;
using namespace dsa;
using namespace core;
using namespace testutil;

vector<string> layKhoaCungBucket(size_t canLay) {
    vector<string> ds;
    for (int i = 0; ds.size() < canLay; i++) {
        string k = "K" + to_string(i);
        if (HashTable<int>::fnv1aHash(k) % 16 == 3) {
            ds.push_back(k);
        }
    }
    return ds;
}

void testHashTableCollisionAndReinsert() {
    HashTable<int> ht;
    vector<string> khoa = layKhoaCungBucket(5);

    for (int i = 0; i < 5; i++) {
        CHECK(ht.insertOrAssign(khoa[i], i));
    }

    // Ghi de khoa cu: tra ve false va cap nhat gia tri
    CHECK(!ht.insertOrAssign(khoa[1], 111));
    CHECK_EQ(*ht.find(khoa[1]), 111);
    ht.insertOrAssign(khoa[1], 1);

    CHECK(ht.erase(khoa[2]));
    CHECK(!ht.contains(khoa[2]));

    int conLai[4] = {0, 1, 3, 4};
    for (int j = 0; j < 4; j++) {
        int idx = conLai[j];
        int* val = ht.find(khoa[idx]);
        CHECK(val != nullptr);
        if (val != nullptr) CHECK_EQ(*val, idx);
    }

    CHECK(ht.insertOrAssign(khoa[2], 22));
    CHECK_EQ(*ht.find(khoa[2]), 22);

    HashTable<string> bangTen;
    CHECK(bangTen.insertOrAssign("25110318", "Nguyen Van Thien Quy"));
    CHECK_EQ(*bangTen.find("25110318"), string("Nguyen Van Thien Quy"));
}

void testHashTableRehashThresholdAndClear() {
    HashTable<int> ht;
    for (int i = 0; i < 12; i++) {
        ht.insertOrAssign("A" + to_string(i), i);
    }
    CHECK(ht.loadFactor() == 0.75);

    ht.insertOrAssign("A12", 12);
    CHECK(ht.loadFactor() == 13.0 / 32.0);
    for (int i = 0; i <= 12; i++) {
        CHECK(ht.contains("A" + to_string(i)));
    }

    ht.clear();
    CHECK(ht.empty());
    CHECK(!ht.contains("A0"));

    for (int i = 0; i < 100000; i++) {
        ht.insertOrAssign("BIG" + to_string(i), i);
    }
    CHECK_EQ((int)ht.size(), 100000);

    int thieu = 0;
    for (int i = 0; i < 100000; i++) {
        int* v = ht.find("BIG" + to_string(i));
        if (v == nullptr || *v != i) thieu++;
    }
    CHECK_EQ(thieu, 0);
}

void testTransferAndRegisterInputErrors() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("C1", "Cau truc du lieu", 3, "FIT"));
    addStudent(reg, makeStudent("SV1", "An", 20));
    addStudent(reg, makeStudent("SV2", "Binh", 20));
    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 5));
    addClass(reg, makeClass("C1_02", "C1", "GV", 3, 420, 570, "R2", 1));

    CHECK_EQ(findStudent(reg, "  sv1  ").status, string("FOUND"));
    CHECK_EQ(findClass(reg, "  c1_01 ").status, string("FOUND"));
    CHECK_EQ(findClass(reg, "C1 01").status, string("NOT_FOUND"));
    CHECK_EQ(findClass(reg, "   ").status, string("INVALID_INPUT"));

    CHECK_EQ(registerClass(reg, " ", "C1_01", "T").status, string("INVALID_INPUT"));
    CHECK_EQ(registerClass(reg, "NOPE", "C1_01", "T").status, string("STUDENT_NOT_FOUND"));
    CHECK_EQ(registerClass(reg, "SV1", "NOPE", "T").status, string("CLASS_NOT_FOUND"));

    registerClass(reg, "SV1", "C1_01", "T1");
    registerClass(reg, "SV2", "C1_02", "T2");

    CHECK_EQ(transferClass(reg, "SV1", "C1_01", "C1_02", "T3").status, string("CLASS_FULL"));
    CHECK_EQ(transferClass(reg, "SV1", "C1_01", "NOPE", "T4").status, string("CLASS_NOT_FOUND"));
    CHECK_EQ(transferClass(reg, "", "C1_01", "C1_02", "T5").status, string("INVALID_INPUT"));

    CHECK_EQ(findClass(reg, "C1_01").data.enrolled_count, 1);
    CHECK_EQ(findClass(reg, "C1_02").data.enrolled_count, 1);
    CHECK_EQ(findStudent(reg, "SV1").data.current_credits, 3);
    CHECK_EQ(findStudent(reg, "SV1").data.enrolled[0].class_id, string("C1_01"));
}

void testTransferPromotesWaitlistAndSameClass() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("DSA", "CTDL", 3, "FIT"));
    addCourse(reg, makeCourse("MTH", "Dai so", 3, "MATH"));
    addCourse(reg, makeCourse("PHY", "Vat ly", 2, "PHYS"));
    addStudent(reg, makeStudent("SV1", "Quy", 6));
    addStudent(reg, makeStudent("SV2", "Uyen", 20));

    addClass(reg, makeClass("DSA_01", "DSA", "GV1", 2, 420, 570, "A1", 1));
    addClass(reg, makeClass("DSA_02", "DSA", "GV2", 4, 420, 570, "A2", 2));
    addClass(reg, makeClass("MTH_01", "MTH", "GV3", 2, 570, 720, "A3", 5));
    addClass(reg, makeClass("PHY_01", "PHY", "GV4", 5, 420, 540, "A4", 5));

    CHECK_EQ(registerClass(reg, "SV1", "DSA_01", "T1").status, string("ENROLLED"));
    CHECK_EQ(registerClass(reg, "SV1", "DSA_02", "T1").status, string("DUPLICATE_COURSE"));
    CHECK_EQ(registerClass(reg, "SV1", "MTH_01", "T1").status, string("ENROLLED"));
    CHECK_EQ(registerClass(reg, "SV1", "PHY_01", "T1").status, string("CREDIT_LIMIT"));

    CHECK_EQ(registerClass(reg, "SV2", "DSA_01", "T2").status, string("WAITLISTED"));
    CHECK_EQ(transferClass(reg, "SV1", "DSA_01", "DSA_01", "T3").status, string("SAME_CLASS"));

    OpResult kq = transferClass(reg, "SV1", "DSA_01", "DSA_02", "T4");
    CHECK_EQ(kq.status, string("TRANSFERRED"));
    CHECK_EQ((int)kq.promotion.promoted.size(), 1);
    CHECK_EQ(kq.promotion.promoted[0].student_id, string("SV2"));
    CHECK_EQ(findStudent(reg, "SV2").data.enrolled[0].class_id, string("DSA_01"));
}

int main() {
    cout << "[1] HashTable va cham, ghi de, xoa giua va kieu string\n";
    testHashTableCollisionAndReinsert();
    cout << "[2] HashTable rehash nguong 0.75, clear va 100.000 khoa\n";
    testHashTableRehashThresholdAndClear();
    cout << "[3] MC1 khoang trang/hoa thuong va chuyen lop that bai giu cho cu\n";
    testTransferAndRegisterInputErrors();
    cout << "[4] Rang buoc dang ky va chuyen lop tu don hang cho lop cu\n";
    testTransferPromotesWaitlistAndSameClass();
    return finishSuite("test_d5_quy");
}
