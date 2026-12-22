// D5 - Quy: HashTable, MC1, YCDX1, dang ky loi (bo sung cho test_hashtable_mc1_yc1.cpp)
#include <string>
#include <vector>

#include "core/Registry.h"
#include "dsa/HashTable.h"
#include "test_common.h"

using namespace core;
using namespace testutil;

// Tim cac khoa roi cung mot bucket khi bang co 16 bucket.
static std::vector<std::string> collidingKeys(std::size_t want) {
    std::vector<std::string> out;
    for (int i = 0; out.size() < want; ++i) {
        std::string k = "K" + std::to_string(i);
        if (dsa::HashTable<int>::fnv1aHash(k) % 16 == 3) out.push_back(k);
    }
    return out;
}

static void testHashTableCollisionAndReinsert() {
    dsa::HashTable<int> ht;
    const auto keys = collidingKeys(5);
    for (int i = 0; i < 5; ++i) CHECK(ht.insertOrAssign(keys[i], i));
    CHECK(ht.erase(keys[2]));  // xoa khoa o giua chuoi
    CHECK(!ht.contains(keys[2]));
    for (int i : {0, 1, 3, 4}) {
        const int* v = ht.find(keys[i]);
        CHECK(v != nullptr);
        if (v) CHECK_EQ(*v, i);
    }
    CHECK(ht.insertOrAssign(keys[2], 22));  // chen lai la khoa moi
    CHECK_EQ(*ht.find(keys[2]), 22);
}

static void testHashTableRehashThresholdAndClear() {
    dsa::HashTable<int> ht;  // 16 bucket
    for (int i = 0; i < 12; ++i) ht.insertOrAssign("A" + std::to_string(i), i);
    CHECK(ht.loadFactor() == 0.75);  // 12/16: chua rehash
    ht.insertOrAssign("A12", 12);
    CHECK(ht.loadFactor() == 13.0 / 32.0);  // vuot nguong: nhan doi
    for (int i = 0; i <= 12; ++i) CHECK(ht.contains("A" + std::to_string(i)));
    ht.clear();
    CHECK(ht.empty());
    CHECK(!ht.contains("A0"));

    for (int i = 0; i < 100000; ++i) ht.insertOrAssign("BIG" + std::to_string(i), i);
    CHECK_EQ(ht.size(), static_cast<std::size_t>(100000));
    int missing = 0;
    for (int i = 0; i < 100000; ++i) {
        const int* v = ht.find("BIG" + std::to_string(i));
        if (!v || *v != i) ++missing;
    }
    CHECK_EQ(missing, 0);
}

static void testTransferAndRegisterInputErrors() {
    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("C1", "C1", 3, "FIT"));
    addStudent(reg, makeStudent("SV1", "A", 20));
    addStudent(reg, makeStudent("SV2", "B", 20));
    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 5));
    addClass(reg, makeClass("C1_02", "C1", "GV", 3, 420, 570, "R2", 1));

    // MC1: ma sinh vien/lop khong phan biet hoa thuong
    CHECK_EQ(findStudent(reg, "sv1").status, std::string("FOUND"));

    // Dang ky loi: thu tu kiem tra dau vao
    CHECK_EQ(registerClass(reg, " ", "C1_01", "T").status, std::string("INVALID_INPUT"));
    CHECK_EQ(registerClass(reg, "NOPE", "C1_01", "T").status, std::string("STUDENT_NOT_FOUND"));
    CHECK_EQ(registerClass(reg, "SV1", "NOPE", "T").status, std::string("CLASS_NOT_FOUND"));

    // EC18: chuyen lop that bai thi trang thai khong doi
    registerClass(reg, "SV1", "C1_01", "T1");
    registerClass(reg, "SV2", "C1_02", "T2");  // lop dich day
    CHECK_EQ(transferClass(reg, "SV1", "C1_01", "C1_02", "T3").status, std::string("CLASS_FULL"));
    CHECK_EQ(transferClass(reg, "SV1", "C1_01", "NOPE", "T4").status,
             std::string("CLASS_NOT_FOUND"));
    CHECK_EQ(transferClass(reg, "", "C1_01", "C1_02", "T5").status, std::string("INVALID_INPUT"));
    CHECK_EQ(findClass(reg, "C1_01").data.enrolled_count, 1);
    CHECK_EQ(findClass(reg, "C1_02").data.enrolled_count, 1);
    CHECK_EQ(findStudent(reg, "SV1").data.current_credits, 3);
    CHECK_EQ(findStudent(reg, "SV1").data.enrolled[0].class_id, std::string("C1_01"));
}

int main() {
    testHashTableCollisionAndReinsert();
    testHashTableRehashThresholdAndClear();
    testTransferAndRegisterInputErrors();
    return finishSuite("test_d5_quy");
}
