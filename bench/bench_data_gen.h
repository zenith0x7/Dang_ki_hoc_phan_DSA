#ifndef BENCH_DATA_GEN_H
#define BENCH_DATA_GEN_H

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "core/Registry.h"

namespace bench {

inline volatile std::size_t g_sink = 0;
inline bool g_csv_mode = false;

struct Stats {
    double minUs = 0.0;
    double maxUs = 0.0;
    double avgUs = 0.0;
    double medUs = 0.0;
};

inline Stats calcStats(std::vector<double> samples) {
    Stats st;
    if (samples.empty()) return st;
    std::sort(samples.begin(), samples.end());
    st.minUs = samples.front();
    st.maxUs = samples.back();
    double sum = 0.0;
    for (std::size_t i = 0; i < samples.size(); i++) {
        sum += samples[i];
    }
    st.avgUs = sum / (double)samples.size();
    st.medUs = samples[samples.size() / 2];
    return st;
}

inline double nowUs() {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration<double, std::micro>(now).count();
}

template <typename Fn>
double measureAvgUs(int trials, Fn&& fn) {
    double totalUs = 0.0;
    for (int t = 0; t < trials; ++t) {
        double t0 = nowUs();
        fn();
        totalUs += nowUs() - t0;
    }
    return totalUs / (double)trials;
}

inline void printSectionBanner(const std::string& title) {
    std::cout << "\n====================================================================\n";
    std::cout << title << "\n";
    std::cout << "====================================================================\n";
}

inline void printTableHeader(const std::string& unitLabel = "us") {
    std::string c1 = "Min(" + unitLabel + ")";
    std::string c2 = "Max(" + unitLabel + ")";
    std::cout << std::left << std::setw(28) << "Operation"
              << std::right << std::setw(10) << c1
              << std::setw(10) << c2
              << std::setw(10) << "Average"
              << std::setw(10) << "Median" << "\n";
    std::cout << "--------------------------------------------------------------------\n";
}

inline void printTableRow(const std::string& name, const Stats& st, int decimals = 1,
                          double scale = 1.0) {
    std::cout << std::fixed << std::setprecision(decimals)
              << std::left << std::setw(28) << name
              << std::right << std::setw(10) << (st.minUs * scale)
              << std::setw(10) << (st.maxUs * scale)
              << std::setw(10) << (st.avgUs * scale)
              << std::setw(10) << (st.medUs * scale) << "\n";
}

inline void emit(const char* component, const std::string& operation, int n, double us) {
    if (!g_csv_mode) return;
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(6) << us;
    std::cout << "CSV," << component << ',' << operation << ',' << n << ',' << oss.str() << '\n';
}

inline std::string padNum(int v, int width) {
    std::ostringstream oss;
    oss << std::setw(width) << std::setfill('0') << v;
    return oss.str();
}

inline int nextRand(int& state) {
    state = (int)(((long long)state * 1103515245LL + 12345LL) & 0x7fffffffLL);
    return state;
}

inline void populateSyntheticClasses(core::Registry& reg, int numClasses, int numCourses = 800,
                                     int seed = 25162136) {
    core::clearRegistry(reg);
    core::setConfig(reg, 20, 5, 1);

    const char* depts[6] = {"FIT", "MATH", "PHYS", "MECH", "ELEC", "ECON"};
    int rng = seed;

    reg.courses.reserve((std::size_t)numCourses);
    reg.courseIndex.reserve((std::size_t)numCourses);
    for (int i = 0; i < numCourses; i++) {
        core::Course c;
        c.course_id = "CRS" + padNum(i, 6);
        c.course_name = "Hoc phan mau " + padNum(i, 6);
        c.credits = 1 + (nextRand(rng) % 5);
        c.department_code = depts[i % 6];
        core::addCourse(reg, c);
    }

    reg.classes.reserve((std::size_t)numClasses);
    reg.classIndex.reserve((std::size_t)numClasses);
    for (int i = 0; i < numClasses; i++) {
        core::ClassSection cls;
        cls.class_id = "CLS" + padNum(i, 6);
        cls.course_id = "CRS" + padNum(i % numCourses, 6);
        cls.lecturer = "GV" + std::to_string(i % 100);
        cls.schedule.day = 2 + (nextRand(rng) % 7);
        cls.schedule.start_minute = 420 + (i % 5) * 120;
        cls.schedule.end_minute = 540 + (i % 5) * 120;
        cls.room = "A" + std::to_string(100 + (i % 50));
        cls.max_capacity = 75;
        core::addClass(reg, cls, false);
        reg.classes.back().enrolled_count = 75 - (nextRand(rng) % 76);
    }
    core::rebuildDayIndices(reg);
}

inline void populateSyntheticStudents(core::Registry& reg, int numStudents) {
    reg.students.reserve((std::size_t)numStudents);
    for (int i = 0; i < numStudents; i++) {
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

inline void populateBulkDataset(core::Registry& reg, int numClasses, int seed) {
    core::clearRegistry(reg);
    core::setConfig(reg, 20, 5, 1);
    int rng = seed;
    int numCourses = (numClasses / 10 > 0) ? (numClasses / 10) : 1;
    const char* depts[6] = {"FIT", "MATH", "PHYS", "MECH", "ELEC", "ECON"};

    reg.courses.reserve((std::size_t)numCourses);
    for (int i = 0; i < numCourses; i++) {
        core::Course c;
        c.course_id = "CRS" + padNum(i, 6);
        c.course_name = "Hoc phan mau " + padNum(i, 6);
        c.credits = 1 + (nextRand(rng) % 5);
        c.department_code = depts[i % 6];
        core::addCourse(reg, c);
    }
    reg.classes.reserve((std::size_t)numClasses);
    for (int i = 0; i < numClasses; i++) {
        core::ClassSection cls;
        cls.class_id = "CLS" + padNum(i, 6);
        cls.course_id = "CRS" + padNum(i % numCourses, 6);
        cls.lecturer = "GV" + std::to_string(i % 100);
        cls.schedule.day = 2 + (i % 7);
        cls.schedule.start_minute = 420 + (i % 5) * 120;
        cls.schedule.end_minute = 540 + (i % 5) * 120;
        cls.room = "A" + std::to_string(100 + (i % 50));
        cls.max_capacity = 10;
        core::addClass(reg, cls, false);
    }
    core::rebuildDayIndices(reg);

    int numStudents = numClasses / 2;
    populateSyntheticStudents(reg, numStudents);
    long long seq = 1;
    for (int s = 0; s < numStudents; s++) {
        bool usedDay[9] = {false};
        int taken = 0;
        for (int attempt = 0; attempt < 12 && taken < 3; attempt++) {
            int ci = nextRand(rng) % numClasses;
            const core::ClassSection& cls = reg.classes[ci];
            if (usedDay[cls.schedule.day] || cls.enrolled_count >= cls.max_capacity) continue;
            if (core::isEnrolledInCourse(reg.students[s], cls.course_id)) continue;
            core::enrollLowLevel(reg, s, ci, "2026-12-20T08:00:00", false, "");
            usedDay[cls.schedule.day] = true;
            taken++;
        }
        if (s % 4 == 0) {
            for (int attempt = 0; attempt < 12; attempt++) {
                int ci = nextRand(rng) % numClasses;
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
