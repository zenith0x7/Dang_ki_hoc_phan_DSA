#ifndef BENCH_DATA_GEN_H
#define BENCH_DATA_GEN_H

#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "core/Registry.h"

namespace bench {

inline volatile std::size_t g_sink = 0;

template <typename Fn>
double measureAvgUs(int trials, Fn&& fn) {
    double totalUs = 0.0;
    for (int t = 0; t < trials; ++t) {
        auto t0 = std::chrono::steady_clock::now();
        fn();
        auto t1 = std::chrono::steady_clock::now();
        totalUs += std::chrono::duration<double, std::micro>(t1 - t0).count();
    }
    return totalUs / static_cast<double>(trials);
}

// Mot dong CSV cho scripts/median.py: CSV,thanh_phan,thao_tac,N,micro_giay
inline void emit(const char* component, const std::string& operation, int n, double us) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(6) << us;
    std::cout << "CSV," << component << ',' << operation << ',' << n << ',' << oss.str() << '\n';
}

inline std::string padNum(int v, int width) {
    std::ostringstream oss;
    oss << std::setw(width) << std::setfill('0') << v;
    return oss.str();
}

inline void populateSyntheticClasses(core::Registry& reg, int numClasses, int numCourses = 800,
                                     uint32_t seed = 25162136) {
    core::clearRegistry(reg);
    core::setConfig(reg, 20, 5, 1);

    static const char* kDepts[] = {"FIT", "MATH", "PHYS", "MECH", "ELEC", "ECON"};
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> crDist(1, 5);
    std::uniform_int_distribution<int> dayDist(2, 8);
    std::uniform_int_distribution<int> slotDist(0, 75);

    reg.courses.reserve(static_cast<std::size_t>(numCourses));
    reg.courseIndex.reserve(static_cast<std::size_t>(numCourses));
    for (int i = 0; i < numCourses; ++i) {
        core::Course c;
        c.course_id = "CRS" + padNum(i, 6);
        c.course_name = "Hoc phan mau " + padNum(i, 6);
        c.credits = crDist(rng);
        c.department_code = kDepts[i % 6];
        core::addCourse(reg, c);
    }

    reg.classes.reserve(static_cast<std::size_t>(numClasses));
    reg.classIndex.reserve(static_cast<std::size_t>(numClasses));
    for (int i = 0; i < numClasses; ++i) {
        core::ClassSection cls;
        cls.class_id = "CLS" + padNum(i, 6);
        cls.course_id = "CRS" + padNum(i % numCourses, 6);
        cls.lecturer = "GV" + std::to_string(i % 100);
        cls.schedule = core::Schedule{dayDist(rng), 420 + (i % 5) * 120, 540 + (i % 5) * 120};
        cls.room = "A" + std::to_string(100 + (i % 50));
        cls.max_capacity = 75;
        core::addClass(reg, cls, false);
        reg.classes.back().enrolled_count = 75 - slotDist(rng);
    }
    core::rebuildDayIndices(reg);
}

// Sinh vien gia lap cho MC1-S: ma "SV" + 8 chu so, tran tin chi 30.
inline void populateSyntheticStudents(core::Registry& reg, int numStudents) {
    reg.students.reserve(static_cast<std::size_t>(numStudents));
    for (int i = 0; i < numStudents; ++i) {
        core::Student s;
        s.student_id = "SV" + padNum(i, 8);
        s.full_name = "Sinh vien " + std::to_string(i);
        s.email = s.student_id + "@student.edu.vn";
        s.major_code = "CNTT";
        s.cohort = "K25";
        s.max_credits = 30;
        core::addStudent(reg, s);
    }
}

// Bo du lieu day du cho bulk load (Muc 5.3 de bai): lop, mon, sinh vien, dang ky va hang cho
// hop le (moi sinh vien hoc 4 lop o 4 ngay khac nhau, khong vuot si so; mot phan vao hang cho
// cua lop da day o ngay khac). Ghi bang ham low-level de dung trang thai ma loadCsv chap nhan.
inline void populateBulkDataset(core::Registry& reg, int numClasses, uint32_t seed) {
    core::clearRegistry(reg);
    core::setConfig(reg, 20, 5, 1);
    std::mt19937 rng(seed);
    const int numCourses = numClasses / 10 > 0 ? numClasses / 10 : 1;
    static const char* kDepts[] = {"FIT", "MATH", "PHYS", "MECH", "ELEC", "ECON"};

    reg.courses.reserve(static_cast<std::size_t>(numCourses));
    for (int i = 0; i < numCourses; ++i) {
        core::Course c;
        c.course_id = "CRS" + padNum(i, 6);
        c.course_name = "Hoc phan mau " + padNum(i, 6);
        c.credits = 1 + static_cast<int>(rng() % 5);
        c.department_code = kDepts[i % 6];
        core::addCourse(reg, c);
    }
    reg.classes.reserve(static_cast<std::size_t>(numClasses));
    for (int i = 0; i < numClasses; ++i) {
        core::ClassSection cls;
        cls.class_id = "CLS" + padNum(i, 6);
        cls.course_id = "CRS" + padNum(i % numCourses, 6);
        cls.lecturer = "GV" + std::to_string(i % 100);
        cls.schedule = core::Schedule{2 + i % 7, 420 + (i % 5) * 120, 540 + (i % 5) * 120};
        cls.room = "A" + std::to_string(100 + (i % 50));
        cls.max_capacity = 10;
        core::addClass(reg, cls, false);
    }
    core::rebuildDayIndices(reg);

    const int numStudents = numClasses * 2;
    populateSyntheticStudents(reg, numStudents);
    int64_t seq = 1;
    for (int s = 0; s < numStudents; ++s) {
        bool usedDay[9] = {false};
        int taken = 0;
        for (int attempt = 0; attempt < 20 && taken < 4; ++attempt) {
            int ci = static_cast<int>(rng() % static_cast<uint32_t>(numClasses));
            const core::ClassSection& cls = reg.classes[ci];
            if (usedDay[cls.schedule.day] || cls.enrolled_count >= cls.max_capacity) continue;
            if (core::isEnrolledInCourse(reg.students[s], cls.course_id)) continue;
            core::enrollLowLevel(reg, s, ci, "2026-12-20T08:00:00", false, "");
            usedDay[cls.schedule.day] = true;
            ++taken;
        }
        // Khoang 1/4 sinh vien vao hang cho mot lop da day, o ngay chua hoc, mon chua hoc.
        if (s % 4 == 0) {
            for (int attempt = 0; attempt < 20; ++attempt) {
                int ci = static_cast<int>(rng() % static_cast<uint32_t>(numClasses));
                const core::ClassSection& cls = reg.classes[ci];
                if (usedDay[cls.schedule.day] || cls.enrolled_count < cls.max_capacity) continue;
                if (core::isEnrolledInCourse(reg.students[s], cls.course_id)) continue;
                if (core::isWaitlistedInCourse(reg, reg.students[s], cls.course_id)) continue;
                core::enqueueWaitingLowLevel(reg, s, ci, seq++, "2026-12-20T09:00:00");
                break;
            }
        }
    }
    core::setConfig(reg, 20, 5, seq);
}

void runBenchLoad();
void runBenchMC1();
void runBenchMC2aSort();
void runBenchWaitlist();
void runBenchTrie();

}  // namespace bench

#endif  // BENCH_DATA_GEN_H
