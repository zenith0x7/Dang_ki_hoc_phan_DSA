#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "bench_data_gen.h"
#include "core/TextNormalizer.h"
#include "dsa/Algorithms.h"

namespace bench {

void runBenchTrie() {
    std::cout << "\n=== BENCH YCDX4 TRIE vs Sorted Array + BinarySearch vs Naive Scan ===\n";
    static const char* kTopics[] = {
        "Cau truc du lieu", "Giai tich", "Dai so tuyen tinh", "Mang may tinh",
        "Co so du lieu",    "He dieu hanh", "Ky thuat lap trinh", "Tri tue nhan tao"};

    for (int n : {10000, 100000}) {
        core::Registry reg;
        core::setConfig(reg, 10, 2, 1);
        reg.courses.reserve(static_cast<std::size_t>(n));
        reg.courseIndex.reserve(static_cast<std::size_t>(n));

        std::vector<std::pair<std::string, std::string>> sortedIds;
        sortedIds.reserve(static_cast<std::size_t>(n));

        for (int i = 0; i < n; ++i) {
            core::Course c;
            c.course_id = "CS" + padNum(i, 6);
            c.course_name = std::string(kTopics[i % 8]) + " " + padNum(i, 6);
            c.credits = 3;
            c.department_code = "FIT";
            core::addCourse(reg, c);
            sortedIds.push_back({reg.courses.back().norm_id, reg.courses.back().course_id});
        }
        dsa::mergeSort(sortedIds, [](const auto& a, const auto& b) { return a.first < b.first; });

        std::vector<std::string> queries = {"cs001", "cs050", "cau truc", "dai so", "mang"};

        double trieUs = measureAvgUs(5, [&]() {
            for (const auto& q : queries) {
                auto r = core::suggestCourses(reg, q, 10);
                g_sink += static_cast<std::size_t>(r.total_matches);
            }
        }) / static_cast<double>(queries.size());

        // Control: sorted array lowerBound on ID prefix
        double bsUs = measureAvgUs(5, [&]() {
            std::string pfx = "cs001";
            auto lo = dsa::lowerBound(sortedIds, pfx,
                                      [](const auto& elem, const std::string& k) {
                                          return elem.first < k;
                                      });
            int found = 0;
            for (std::size_t i = lo; i < sortedIds.size() && found < 10; ++i) {
                if (!core::startsWith(sortedIds[i].first, pfx)) break;
                ++found;
            }
            g_sink += static_cast<std::size_t>(found);
        });

        double naiveUs = measureAvgUs(3, [&]() {
            std::string pfx = "cs001";
            int found = 0;
            for (const auto& c : reg.courses) {
                if (core::startsWith(c.norm_id, pfx) || core::startsWith(c.norm_name, pfx)) {
                    ++found;
                }
            }
            g_sink += static_cast<std::size_t>(found);
        });

        std::cout << "  |R|=" << std::setw(6) << n << " | Trie(K=10)=" << std::fixed
                  << std::setprecision(1) << trieUs << " us/q | SortedArr+BS(ID)=" << bsUs
                  << " us/q | NaiveScan=" << naiveUs << " us/q\n";
    }
}

}  // namespace bench
