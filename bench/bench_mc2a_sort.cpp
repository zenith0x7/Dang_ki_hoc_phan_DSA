#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "bench_data_gen.h"
#include "dsa/Algorithms.h"

namespace bench {

namespace {

struct SortItem {
    int slots = 0;
    std::string class_id;
};

struct SortItemCmp {
    bool operator()(const SortItem& a, const SortItem& b) const noexcept {
        if (a.slots != b.slots) return a.slots > b.slots;
        return a.class_id < b.class_id;
    }
};

}  // namespace

void runBenchMC2aSort() {
    std::cout << "\n=== BENCH 7.1 MERGE SORT (MS1-MS4 at 100, 1K, 10K, 100K) ===\n";
    SortItemCmp cmp;

    for (int n : {100, 1000, 10000, 100000}) {
        std::mt19937 rng(25162136 + static_cast<uint32_t>(n));
        std::uniform_int_distribution<int> slotDist(0, 75);
        std::uniform_int_distribution<int> pctDist(0, 99);

        std::vector<SortItem> ms1(n), ms2(n);
        for (int i = 0; i < n; ++i) {
            std::string id = "CLS" + padNum(i, 6);
            ms1[i] = SortItem{slotDist(rng), id};
            ms2[i] = SortItem{(pctDist(rng) < 70) ? 0 : (1 + slotDist(rng) % 75), id};
        }
        std::vector<SortItem> ms3 = ms1;
        std::sort(ms3.begin(), ms3.end(), [&](const SortItem& a, const SortItem& b) {
            return cmp(b, a);
        });
        std::vector<SortItem> ms4 = ms1;
        std::sort(ms4.begin(), ms4.end(), cmp);

        auto benchSet = [&](const std::vector<SortItem>& src) {
            return measureAvgUs(3, [&]() {
                std::vector<SortItem> copy = src;
                dsa::mergeSort(copy, cmp);
                g_sink += static_cast<std::size_t>(copy.front().slots);
            });
        };

        double t1 = benchSet(ms1);
        double t2 = benchSet(ms2);
        double t3 = benchSet(ms3);
        double t4 = benchSet(ms4);
        double tStd = measureAvgUs(3, [&]() {
            std::vector<SortItem> copy = ms1;
            std::stable_sort(copy.begin(), copy.end(), cmp);
            g_sink += static_cast<std::size_t>(copy.front().slots);
        });

        std::cout << "  N=" << std::setw(6) << n << " | MS1(rand)=" << std::fixed
                  << std::setprecision(1) << t1 << " us | MS2(70% 0)=" << t2
                  << " us | MS3(rev)=" << t3 << " us | MS4(sorted)=" << t4
                  << " us | std::stable_sort=" << tStd << " us\n";
    }

    std::cout << "\n=== BENCH MC2(a) FILTER (dayIndex + BinarySearch + MergeSort vs Naive) ===\n";
    for (int n : {10000, 100000}) {
        core::Registry reg;
        populateSyntheticClasses(reg, n, 800, 303);

        double indexedUs = measureAvgUs(5, [&]() {
            auto r = core::filterClasses(reg, 2, 3, 2, "FIT");
            g_sink += r.items.size();
        });

        double naiveUs = measureAvgUs(5, [&]() {
            std::vector<int> matched;
            for (int i = 0; i < static_cast<int>(reg.classes.size()); ++i) {
                const auto& cls = reg.classes[i];
                if (cls.schedule.day != 2) continue;
                const auto& crs = reg.courses[*reg.courseIndex.find(cls.course_id)];
                if (crs.credits < 2 || crs.credits > 3 || crs.department_code != "FIT") continue;
                matched.push_back(i);
            }
            dsa::mergeSort(matched, core::ClassSlotComparator{&reg});
            g_sink += matched.size();
        });

        std::cout << "  N=" << std::setw(6) << n << " | Indexed(dayIndex+BS)=" << std::fixed
                  << std::setprecision(1) << indexedUs << " us | NaiveScan+Sort=" << naiveUs
                  << " us | Speedup=" << std::setprecision(2)
                  << (naiveUs / (indexedUs > 1e-6 ? indexedUs : 1e-6)) << "x\n";
    }
}

}  // namespace bench
