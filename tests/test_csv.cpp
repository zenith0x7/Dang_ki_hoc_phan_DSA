#include <filesystem>
#include <fstream>
#include <string>

#include "core/Registry.h"
#include "persistence/CsvStore.h"
#include "test_common.h"

using namespace core;
using namespace persistence;
using namespace testutil;

static void writeFile(const std::filesystem::path& p, const std::string& content) {
    std::filesystem::create_directories(p.parent_path());
    std::ofstream fout(p);
    fout << content;
}

static void testConfigNegativeAbortEC03() {
    std::filesystem::path dir = std::filesystem::temp_directory_path() / "dsa_nhom3_test_badcfg";
    std::filesystem::remove_all(dir);
    writeFile(dir / "config.csv", "k,n,next_seq_no\n-1,2,1\n");
    writeFile(dir / "students.csv", "student_id,full_name,email,major_code,cohort,max_credits\n");
    writeFile(dir / "courses.csv", "course_id,course_name,credits,department_code\n");
    writeFile(dir / "classes.csv",
              "class_id,course_id,lecturer,day,start_minute,end_minute,room,max_capacity,is_added\n");
    writeFile(dir / "enrollments.csv",
              "record_type,student_id,class_id,course_id,enrolled_at,is_special,special_reason,seq_no,timestamp\n");

    Registry reg;
    auto rep = loadCsv(reg, dir.string());
    CHECK(!rep.ok);
    CHECK(!rep.errors.empty());
    std::filesystem::remove_all(dir);
}

static void testEC03EC29EC30EC32AndRoundTrip() {
    std::filesystem::path dir = std::filesystem::temp_directory_path() / "dsa_nhom3_test_full";
    std::filesystem::remove_all(dir);

    // EC30: saved next_seq_no = 50 (too small), waitlist has seq_no 15420 & 100 (out of order!)
    writeFile(dir / "config.csv", "k,n,next_seq_no\n2,2,50\n");

    // EC03 (dup SV1, bad max_credits) + EC32 (wrong stored current_credits = 99)
    writeFile(dir / "students.csv",
              "student_id,full_name,email,major_code,cohort,max_credits,current_credits\n"
              "SV1,Nguyen A,a@e,CNTT,K25,20,99\n"
              "SV1,Dup A,dup@e,CNTT,K25,20,0\n"
              "SV2,Tran B,b@e,CNTT,K25,20,0\n"
              "SV3,Le C,c@e,CNTT,K25,20,0\n"
              "SV4,Pham D,d@e,CNTT,K25,20,0\n"
              "SV5,Vo E,e@e,CNTT,K25,20,0\n"
              "BAD_SV,Zero Cr,z@e,CNTT,K25,0,0\n");

    // EC03: empty course_name allowed!
    writeFile(dir / "courses.csv",
              "course_id,course_name,credits,department_code\n"
              "DSA101,Cấu trúc dữ liệu,3,FIT\n"
              "EMPTY01,,2,FIT\n");

    // EC29 class cap=1 + EC32 wrong stored enrolled_count=10 + orphan course skipped
    writeFile(dir / "classes.csv",
              "class_id,course_id,lecturer,day,start_minute,end_minute,room,max_capacity,is_added,enrolled_count,special_count,waitlist_count\n"
              "DSA101_01,DSA101,GV1,2,420,570,R1,1,false,10,0,0\n"
              "ORPHAN_01,NO_COURSE,GV2,3,420,570,R2,10,false,0,0,0\n");

    // Mix of valid normal (1), valid SPECIAL overflow -> 2/1 (EC29), invalid normal overflow -> rejected (EC29),
    // RB6 conflict (SV1 also WAITLISTED -> Enrollment kept, waitlist dropped),
    // EC30 out-of-order seq_no 15420 & 100
    writeFile(dir / "enrollments.csv",
              "record_type,student_id,class_id,course_id,enrolled_at,is_special,special_reason,seq_no,timestamp\n"
              "ENROLLED,SV1,DSA101_01,DSA101,2026-12-01T08:00:00,false,,,\n"
              "ENROLLED,SV2,DSA101_01,DSA101,2026-12-01T08:01:00,true,Tot nghiep,,\n"
              "ENROLLED,SV3,DSA101_01,DSA101,2026-12-01T08:02:00,false,,,\n"
              "WAITLISTED,SV1,DSA101_01,DSA101,,,,90,2026-12-01T08:03:00\n"
              "WAITLISTED,SV5,DSA101_01,DSA101,,,,15420,2026-12-01T08:05:00\n"
              "WAITLISTED,SV4,DSA101_01,DSA101,,,,100,2026-12-01T08:04:00\n");

    Registry reg;
    auto rep = loadCsv(reg, dir.string());
    CHECK(rep.ok);
    CHECK_EQ(rep.students_loaded, 5);
    CHECK_EQ(rep.courses_loaded, 2);
    CHECK_EQ(rep.classes_loaded, 1);
    CHECK_EQ(rep.enrollments_loaded, 2);  // SV1 normal + SV2 SPECIAL; SV3 rejected (EC29)
    CHECK_EQ(rep.waitlist_loaded, 2);     // SV4 (100), SV5 (15420); SV1 dropped (RB6)
    CHECK(rep.rows_skipped >= 5);
    CHECK(!rep.warnings.empty());

    // Verify EC30: SV4 rank 1 (seq 100), SV5 rank 2 (seq 15420), next_seq_no == 15421
    CHECK_EQ(waitlistRank(reg, "SV4", "DSA101_01").rank, 1);
    CHECK_EQ(waitlistRank(reg, "SV5", "DSA101_01").rank, 2);
    CHECK_EQ(reg.next_seq_no, static_cast<int64_t>(15421));

    // New waitlist entry gets seq_no 15421 (behind everyone!)
    auto newW = registerClass(reg, "SV3", "DSA101_01", "2026-12-02T09:00:00");
    CHECK_EQ(newW.status, std::string("WAITLISTED"));
    CHECK_EQ(newW.seq_no, static_cast<int64_t>(15421));
    CHECK_EQ(waitlistRank(reg, "SV3", "DSA101_01").rank, 3);

    // EC32 recomputed counters
    CHECK_EQ(findStudent(reg, "SV1").data.current_credits, 3);
    CHECK_EQ(findClass(reg, "DSA101_01").data.enrolled_count, 2);
    CHECK_EQ(findClass(reg, "DSA101_01").data.special_count, 1);
    CHECK_EQ(findClass(reg, "DSA101_01").data.waitlist_count, 3);

    // Round-trip saveCsv -> loadCsv preserves everything
    std::filesystem::path dir2 = std::filesystem::temp_directory_path() / "dsa_nhom3_test_saved";
    std::filesystem::remove_all(dir2);
    auto sr = saveCsv(reg, dir2.string());
    CHECK(sr.ok);

    Registry reg2;
    auto rep2 = loadCsv(reg2, dir2.string());
    CHECK(rep2.ok);
    CHECK_EQ(rep2.enrollments_loaded, 2);
    CHECK_EQ(rep2.waitlist_loaded, 3);
    CHECK_EQ(reg2.next_seq_no, static_cast<int64_t>(15422));
    CHECK_EQ(findClass(reg2, "DSA101_01").data.special_count, 1);
    CHECK_EQ(waitlistRank(reg2, "SV3", "DSA101_01").rank, 3);

    std::filesystem::remove_all(dir);
    std::filesystem::remove_all(dir2);
}

int main() {
    testConfigNegativeAbortEC03();
    testEC03EC29EC30EC32AndRoundTrip();
    return finishSuite("test_csv");
}
