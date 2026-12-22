// D5 - Tu: CSV (round-trip, BOM/CRLF, tep hong), YCDX5, nghiep vu PDT
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "core/Registry.h"
#include "persistence/CsvStore.h"
#include "test_common.h"

using namespace core;
using namespace persistence;
using namespace testutil;
namespace fs = std::filesystem;

static std::string readAll(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static void writeBin(const fs::path& p, const std::string& s) {
    std::ofstream f(p, std::ios::binary);
    f << s;
}

static const char* kFiles[] = {"config.csv", "students.csv", "courses.csv", "classes.csv",
                               "enrollments.csv"};

static void testRoundTripSpecialCharacters() {
    const fs::path d1 = fs::temp_directory_path() / "d5_tu_rt1";
    const fs::path d2 = fs::temp_directory_path() / "d5_tu_rt2";
    fs::remove_all(d1);
    fs::remove_all(d2);

    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("C1",
                              "C\xE1\xBA\xA5u tr\xC3\xBA"
                              "c, \"DSA\"",
                              3, "FIT"));
    addStudent(reg, makeStudent("S1", "Nguyen, \"An\"", 20));
    addClass(reg, makeClass("C1_01", "C1", "GV, TS", 2, 420, 570, "R1", 0));
    specialEnroll(reg, "S1", "C1_01", "Ly do: a, b, \"c\"", "T1");

    CHECK(saveCsv(reg, d1.string()).ok);
    Registry back;
    CHECK(loadCsv(back, d1.string()).ok);
    CHECK(saveCsv(back, d2.string()).ok);
    for (const char* f : kFiles) CHECK(readAll(d1 / f) == readAll(d2 / f));
    CHECK_EQ(findStudent(back, "S1").data.full_name, std::string("Nguyen, \"An\""));
    CHECK_EQ(findStudent(back, "S1").data.enrolled[0].special_reason,
             std::string("Ly do: a, b, \"c\""));

    // BOM + CRLF van nap duoc
    for (const char* f : kFiles) {
        std::string out = "\xEF\xBB\xBF";
        for (char c : readAll(d1 / f)) {
            if (c == '\r') continue;  // Windows da ghi san CRLF
            if (c == '\n') out += '\r';
            out += c;
        }
        writeBin(d2 / f, out);
    }
    Registry crlf;
    const auto rep = loadCsv(crlf, d2.string());
    CHECK(rep.ok);
    CHECK_EQ(rep.rows_skipped, 0);
    CHECK_EQ(rep.enrollments_loaded, 1);

    // Dong hong: bi bo qua, chuong trinh khong dung
    writeBin(d2 / "students.csv",
             "student_id,full_name,email,major_code,cohort,max_credits\n"
             "S1,A,a@e,CNTT,K25,20\n"
             "S2,B,b@e,CNTT,K25,12x\n"
             "S3,C,c@e,CNTT,K25,99999999999\n"
             "S4,D\n"
             "\n");
    Registry bad;
    const auto rb = loadCsv(bad, d2.string());
    CHECK(rb.ok);
    CHECK_EQ(rb.students_loaded, 1);
    CHECK(rb.rows_skipped >= 3);

    fs::remove(d2 / "courses.csv");
    Registry missing;
    CHECK(!loadCsv(missing, d2.string()).ok);

    fs::remove_all(d1);
    fs::remove_all(d2);
}

static void testSpecialEnrollAndAdminErrors() {
    Registry reg;
    setConfig(reg, 0, 2, 1);
    addCourse(reg, makeCourse("C1", "C1", 3, "FIT"));
    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 1));
    for (int i = 1; i <= 4; ++i) {
        addStudent(reg, makeStudent("S" + std::to_string(i), "S", 20));
    }
    CHECK_EQ(specialEnroll(reg, "", "C1_01", "x", "T").status, std::string("INVALID_INPUT"));
    CHECK_EQ(specialEnroll(reg, "NOPE", "C1_01", "x", "T").status,
             std::string("STUDENT_NOT_FOUND"));
    CHECK_EQ(specialEnroll(reg, "S1", "NOPE", "x", "T").status, std::string("CLASS_NOT_FOUND"));
    registerClass(reg, "S1", "C1_01", "T1");
    CHECK_EQ(specialEnroll(reg, "S1", "C1_01", "x", "T").status, std::string("ALREADY_ENROLLED"));

    // EC20: loi mo them lop
    registerClass(reg, "S2", "C1_01", "T2");
    registerClass(reg, "S3", "C1_01", "T3");
    registerClass(reg, "S4", "C1_01", "T4");
    const Schedule s{3, 420, 570};
    CHECK_EQ(openExtraClass(reg, "NOPE", "C1_02", "GV", s, "R", 5).status,
             std::string("COURSE_NOT_FOUND"));
    CHECK_EQ(openExtraClass(reg, "C1", "C1_01", "GV", s, "R", 5).status,
             std::string("DUPLICATE_CLASS_ID"));
    CHECK_EQ(openExtraClass(reg, "C1", "C1_02", "GV", s, "R", 0).status,
             std::string("INVALID_CAPACITY"));
    CHECK_EQ(openExtraClass(reg, "C1", "C1_02", "GV", Schedule{9, 420, 570}, "R", 5).status,
             std::string("INVALID_SCHEDULE"));

    // EC21: tang si so thi don dung so cho moi, theo thu tu cho
    CHECK_EQ(updateCapacity(reg, "C1_01", -1, "T").status, std::string("INVALID_CAPACITY"));
    CHECK_EQ(updateCapacity(reg, "NOPE", 5, "T").status, std::string("CLASS_NOT_FOUND"));
    const auto up = updateCapacity(reg, "C1_01", 3, "T5");
    CHECK_EQ(up.promotion.promoted.size(), static_cast<std::size_t>(2));
    CHECK_EQ(waitlistRank(reg, "S4", "C1_01").rank, 1);
}

int main() {
    testRoundTripSpecialCharacters();
    testSpecialEnrollAndAdminErrors();
    return finishSuite("test_d5_tu");
}
