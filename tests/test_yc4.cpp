#include <string>

#include "core/Registry.h"
#include "core/TextNormalizer.h"
#include "test_common.h"

using namespace core;
using namespace testutil;

static void testVietnameseNormalizationNFCAndNFD() {
    CHECK_EQ(normalizeSearch("  Cấu   trúc dữ liệu  "), std::string("cau truc du lieu"));
    CHECK_EQ(normalizeSearch("ĐẠI SỐ TUYẾN TÍNH"), std::string("dai so tuyen tinh"));
    CHECK_EQ(normalizeSearch("đại số"), std::string("dai so"));
    // NFD decomposed "Cấu" = C + a + U+0302 + U+0301 + u
    std::string nfdCau = "Ca\xCC\x82\xCC\x81" "u tru\xCC\x81" "c";
    CHECK_EQ(normalizeSearch(nfdCau), std::string("cau truc"));
    // Special chars preserved literally
    CHECK_EQ(normalizeSearch("  @C++*100%  "), std::string("@c++*100%"));
}

static void testYCDX4PrefixAutocompleteAndEC33toEC35() {
    Registry reg;
    setConfig(reg, 0, 2, 1);

    // Core Vietnamese & edge courses
    addCourse(reg, makeCourse("DASA230179", "Cấu trúc dữ liệu và giải thuật", 3, "FIT"));
    addCourse(reg, makeCourse("MATH132401", "Đại số tuyến tính", 3, "MATH"));
    addCourse(reg, makeCourse("MATH132501", "Giải tích 1", 3, "MATH"));
    // EC35: Course matching BOTH course_id and course_name for prefix "cs"
    addCourse(reg, makeCourse("CS101", "CS Fundamentals", 3, "FIT"));
    addCourse(reg, makeCourse("FIT202", "CS Architecture", 3, "FIT"));
    // EC03: Empty course_name still matches by course_id
    addCourse(reg, makeCourse("EMPTY999", "", 2, "FIT"));
    // Two courses with identical normalized name (tie-break by course_id asc)
    addCourse(reg, makeCourse("DUP_B", "Đồ họa", 3, "FIT"));
    addCourse(reg, makeCourse("DUP_A", "Do hoa", 3, "FIT"));

    // Add 45 courses with prefix "GEN" to test K_limit = 10 -> returned 10, total 45, remaining 35
    for (int i = 1; i <= 45; ++i) {
        std::string num = (i < 10 ? "0" : "") + std::to_string(i);
        addCourse(reg, makeCourse("GEN" + num, "General Course " + num, 2, "GEN"));
    }

    // EC33: invalid prefix & invalid limit (INVALID_PREFIX checked BEFORE INVALID_LIMIT)
    CHECK_EQ(suggestCourses(reg, "", 0).status, std::string("INVALID_PREFIX"));
    CHECK_EQ(suggestCourses(reg, "    ", 10).status, std::string("INVALID_PREFIX"));
    CHECK_EQ(suggestCourses(reg, std::string(51, 'a'), 10).status, std::string("INVALID_PREFIX"));
    CHECK_EQ(suggestCourses(reg, "gen", 0).status, std::string("INVALID_LIMIT"));
    CHECK_EQ(suggestCourses(reg, "gen", 51).status, std::string("INVALID_LIMIT"));

    // EC34: accent-insensitive, case-insensitive, multi-space equivalence
    auto r1 = suggestCourses(reg, "cau truc", 10);
    auto r2 = suggestCourses(reg, "  Cấu    Trúc ", 10);
    CHECK_EQ(r1.status, std::string("OK"));
    CHECK_EQ(r2.status, std::string("OK"));
    CHECK_EQ(r1.total_matches, 1);
    CHECK_EQ(r1.items[0].course_id, r2.items[0].course_id);
    CHECK_EQ(r1.items[0].match_by, std::string("NAME"));
    CHECK_EQ(r1.items[0].open_class_count, 0);  // RB-YCĐX4.1: 0 open classes still returned!

    auto rDaiSo1 = suggestCourses(reg, "dai so", 10);
    auto rDaiSo2 = suggestCourses(reg, "Đại số", 10);
    CHECK_EQ(rDaiSo1.total_matches, 1);
    CHECK_EQ(rDaiSo1.items[0].course_id, rDaiSo2.items[0].course_id);

    // Middle-of-name substring must NOT match
    auto rMid = suggestCourses(reg, "liệu", 10);
    CHECK_EQ(rMid.status, std::string("NO_MATCH"));
    CHECK_EQ(rMid.total_matches, 0);
    CHECK(rMid.items.empty());

    // EC35: overlap course CS101 matches BOTH ID and NAME -> appears ONCE in Group A, total_matches = 2!
    auto rCs = suggestCourses(reg, "cs", 10);
    CHECK_EQ(rCs.status, std::string("OK"));
    CHECK_EQ(rCs.total_matches, 2);
    CHECK_EQ(rCs.returned_count, 2);
    CHECK_EQ(rCs.remaining, 0);
    CHECK_EQ(rCs.items[0].course_id, std::string("CS101"));
    CHECK_EQ(rCs.items[0].match_by, std::string("ID"));
    CHECK_EQ(rCs.items[1].course_id, std::string("FIT202"));
    CHECK_EQ(rCs.items[1].match_by, std::string("NAME"));

    // Tie-break identical normalized name by course_id asc
    auto rDup = suggestCourses(reg, "do hoa", 10);
    CHECK_EQ(rDup.total_matches, 2);
    CHECK_EQ(rDup.items[0].course_id, std::string("DUP_A"));
    CHECK_EQ(rDup.items[1].course_id, std::string("DUP_B"));

    // Empty course_name matches by ID without error
    auto rEmptyName = suggestCourses(reg, "empty", 10);
    CHECK_EQ(rEmptyName.status, std::string("OK"));
    CHECK_EQ(rEmptyName.total_matches, 1);
    CHECK_EQ(rEmptyName.items[0].course_id, std::string("EMPTY999"));

    // 45 matches with K_limit = 10 -> returned 10, total 45, remaining 35
    auto rGen = suggestCourses(reg, "gen", 10);
    CHECK_EQ(rGen.status, std::string("OK"));
    CHECK_EQ(rGen.total_matches, 45);
    CHECK_EQ(rGen.returned_count, 10);
    CHECK_EQ(rGen.remaining, 35);

    // RB-YCĐX4.8: monotonicity on total_matches
    auto rGen0 = suggestCourses(reg, "gen0", 10);
    CHECK(rGen0.total_matches <= rGen.total_matches);
    CHECK_EQ(rGen0.total_matches, 9);  // GEN01..GEN09

    // RB-YCĐX4.7: open_class_count reflects openExtraClass immediately
    addStudent(reg, makeStudent("S1", "S1", 20));
    addClass(reg, makeClass("DASA230179_01", "DASA230179", "GV", 2, 420, 570, "R1", 0));
    registerClass(reg, "S1", "DASA230179_01", "T1");
    CHECK_EQ(suggestCourses(reg, "dasa", 10).items[0].open_class_count, 1);
    CHECK_EQ(openExtraClass(reg, "DASA230179", "DASA230179_02", "GV2", Schedule{3, 420, 570}, "R2", 30).status,
             std::string("CLASS_CREATED"));
    CHECK_EQ(suggestCourses(reg, "dasa", 10).items[0].open_class_count, 2);
}

int main() {
    testVietnameseNormalizationNFCAndNFD();
    testYCDX4PrefixAutocompleteAndEC33toEC35();
    return finishSuite("test_yc4");
}
