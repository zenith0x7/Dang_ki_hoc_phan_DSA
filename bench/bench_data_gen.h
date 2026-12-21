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

void runBenchLoad();
void runBenchMC1();
void runBenchMC2aSort();
void runBenchWaitlist();
void runBenchTrie();

}  // namespace bench

#endif  // BENCH_DATA_GEN_H
