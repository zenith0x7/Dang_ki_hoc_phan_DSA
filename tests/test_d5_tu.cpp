#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "core/Registry.h"
#include "persistence/CsvStore.h"
#include "test_common.h"

using namespace std;
using namespace core;
using namespace persistence;
using namespace testutil;
namespace fs = filesystem;

string docFile(const fs::path& p) {
    ifstream f(p, ios::binary);
    string s = "";
    char ch;
    while (f.get(ch)) {
        s += ch;
    }
    return s;
}

void ghiFile(const fs::path& p, const string& s) {
    ofstream f(p, ios::binary);
    f << s;
}

void testRoundTripSpecialCharacters() {
    const char* tep[5] = {"config.csv", "students.csv", "courses.csv", "classes.csv", "enrollments.csv"};
    fs::path d1 = fs::temp_directory_path() / "d5_tu_rt1";
    fs::path d2 = fs::temp_directory_path() / "d5_tu_rt2";
    fs::remove_all(d1);
    fs::remove_all(d2);

    Registry reg;
    setConfig(reg, 2, 2, 1);
    addCourse(reg, makeCourse("C1", "Cấu trúc, \"DSA\"", 3, "FIT"));
    addStudent(reg, makeStudent("S1", "Nguyen, \"An\"", 20));
    addClass(reg, makeClass("C1_01", "C1", "GV, TS", 2, 420, 570, "R1", 0));
    specialEnroll(reg, "S1", "C1_01", "Ly do: a, b, \"c\"", "T1");

    CHECK(saveCsv(reg, d1.string()).ok);

    Registry napLai;
    CHECK(loadCsv(napLai, d1.string()).ok);
    CHECK(saveCsv(napLai, d2.string()).ok);

    for (int i = 0; i < 5; i++) {
        CHECK(docFile(d1 / tep[i]) == docFile(d2 / tep[i]));
    }
    CHECK_EQ(findStudent(napLai, "S1").data.full_name, string("Nguyen, \"An\""));
    CHECK_EQ(findStudent(napLai, "S1").data.enrolled[0].special_reason, string("Ly do: a, b, \"c\""));

    for (int i = 0; i < 5; i++) {
        string goc = docFile(d1 / tep[i]);
        string out = "\xEF\xBB\xBF";
        for (size_t j = 0; j < goc.size(); j++) {
            if (goc[j] == '\r') continue;
            if (goc[j] == '\n') out += '\r';
            out += goc[j];
        }
        ghiFile(d2 / tep[i], out);
    }

    Registry crlf;
    LoadReport bc1 = loadCsv(crlf, d2.string());
    CHECK(bc1.ok);
    CHECK_EQ(bc1.rows_skipped, 0);
    CHECK_EQ(bc1.enrollments_loaded, 1);

    ghiFile(d2 / "students.csv",
            "student_id,full_name,email,major_code,cohort,max_credits\n"
            "S1,A,a@e,CNTT,K25,20\n"
            "S2,B,b@e,CNTT,K25,12x\n"
            "S3,C,c@e,CNTT,K25,99999999999\n"
            "S4,D\n\n");

    Registry hong;
    LoadReport bc2 = loadCsv(hong, d2.string());
    CHECK(bc2.ok);
    CHECK_EQ(bc2.students_loaded, 1);
    CHECK(bc2.rows_skipped >= 3);

    fs::remove(d2 / "courses.csv");
    Registry thieu;
    CHECK(!loadCsv(thieu, d2.string()).ok);

    fs::remove_all(d1);
    fs::remove_all(d2);
}

void testSpecialEnrollAndAdminErrors() {
    Registry reg;
    setConfig(reg, 0, 2, 1);
    addCourse(reg, makeCourse("C1", "CTDL", 3, "FIT"));
    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 1));

    for (int i = 1; i <= 4; i++) {
        addStudent(reg, makeStudent("S" + to_string(i), "SV", 20));
    }

    CHECK_EQ(specialEnroll(reg, "", "C1_01", "Ly do", "T").status, string("INVALID_INPUT"));
    CHECK_EQ(specialEnroll(reg, "NOPE", "C1_01", "Ly do", "T").status, string("STUDENT_NOT_FOUND"));
    CHECK_EQ(specialEnroll(reg, "S1", "NOPE", "Ly do", "T").status, string("CLASS_NOT_FOUND"));

    registerClass(reg, "S1", "C1_01", "T1");
    CHECK_EQ(specialEnroll(reg, "S1", "C1_01", "Ly do", "T").status, string("ALREADY_ENROLLED"));

    registerClass(reg, "S2", "C1_01", "T2");
    registerClass(reg, "S3", "C1_01", "T3");
    registerClass(reg, "S4", "C1_01", "T4");

    Schedule caHople;
    caHople.day = 3;
    caHople.start_minute = 420;
    caHople.end_minute = 570;

    CHECK_EQ(openExtraClass(reg, "NOPE", "C1_02", "GV", caHople, "R", 5).status, string("COURSE_NOT_FOUND"));
    CHECK_EQ(openExtraClass(reg, "C1", "C1_01", "GV", caHople, "R", 5).status, string("DUPLICATE_CLASS_ID"));
    CHECK_EQ(openExtraClass(reg, "C1", "C1_02", "GV", caHople, "R", 0).status, string("INVALID_CAPACITY"));

    Schedule caSai;
    caSai.day = 9;
    caSai.start_minute = 420;
    caSai.end_minute = 570;
    CHECK_EQ(openExtraClass(reg, "C1", "C1_02", "GV", caSai, "R", 5).status, string("INVALID_SCHEDULE"));

    CHECK_EQ(updateCapacity(reg, "C1_01", -1, "T").status, string("INVALID_CAPACITY"));
    CHECK_EQ(updateCapacity(reg, "NOPE", 5, "T").status, string("CLASS_NOT_FOUND"));

    OpResult tang = updateCapacity(reg, "C1_01", 3, "T5");
    CHECK_EQ((int)tang.promotion.promoted.size(), 2);
    CHECK_EQ(waitlistRank(reg, "S4", "C1_01").rank, 1);
}

void testBlankReasonAndWaitlistOrderRoundTrip() {
    fs::path dir = fs::temp_directory_path() / "d5_tu_wl_order";
    fs::remove_all(dir);

    Registry reg;
    setConfig(reg, 0, 2, 1);
    addCourse(reg, makeCourse("C1", "Co so du lieu", 3, "FIT"));
    addClass(reg, makeClass("C1_01", "C1", "GV", 2, 420, 570, "R1", 1));
    addStudent(reg, makeStudent("SV0", "Giu", 20));
    addStudent(reg, makeStudent("SV1", "Mot", 20));
    addStudent(reg, makeStudent("SV2", "Hai", 20));
    addStudent(reg, makeStudent("SV3", "Ba", 20));

    CHECK_EQ(specialEnroll(reg, "SV1", "C1_01", "   \t  ", "T0").status, string("MISSING_REASON"));

    registerClass(reg, "SV0", "C1_01", "T0");
    registerClass(reg, "SV2", "C1_01", "T1");
    registerClass(reg, "SV1", "C1_01", "T2");
    registerClass(reg, "SV3", "C1_01", "T3");

    Schedule caThem;
    caThem.day = 5;
    caThem.start_minute = 420;
    caThem.end_minute = 570;
    CHECK_EQ(openExtraClass(reg, "C1", "C1_02", "GV2", caThem, "R2", 25).status, string("CLASS_CREATED"));

    CHECK(saveCsv(reg, dir.string()).ok);

    Registry napLai;
    LoadReport bc = loadCsv(napLai, dir.string());
    CHECK(bc.ok);
    CHECK_EQ(bc.students_loaded, 4);
    CHECK_EQ(bc.courses_loaded, 1);
    CHECK_EQ(bc.classes_loaded, 2);
    CHECK_EQ(bc.enrollments_loaded, 1);
    CHECK_EQ(bc.waitlist_loaded, 3);
    CHECK(findClass(napLai, "C1_02").data.is_added);
    CHECK_EQ(waitlistRank(napLai, "SV2", "C1_01").rank, 1);
    CHECK_EQ(waitlistRank(napLai, "SV1", "C1_01").rank, 2);
    CHECK_EQ(waitlistRank(napLai, "SV3", "C1_01").rank, 3);

    fs::remove_all(dir);
}

int main() {
    cout << "[1] CSV ky tu dac biet, BOM/CRLF va bo qua dong hong\n";
    testRoundTripSpecialCharacters();
    cout << "[2] Dac cach YCDX5, mo them lop va tang si so\n";
    testSpecialEnrollAndAdminErrors();
    cout << "[3] Chan ly do rong va luu/nap du 5 thuc the CSV\n";
    testBlankReasonAndWaitlistOrderRoundTrip();
    return finishSuite("test_d5_tu");
}
