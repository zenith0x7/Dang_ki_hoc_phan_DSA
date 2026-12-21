#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "bench_data_gen.h"

namespace bench {

void runBenchMC1() {
    std::cout << "\n=== BENCH MC1 (HashTable vs Linear Scan, 10K & 100K classes) ===\n";
    const int kQueries = 2000;

    for (int n : {10000, 100000}) {
        core::Registry reg;
        populateSyntheticClasses(reg, n, 800, 202);

        std::mt19937 rng(42);
        std::uniform_int_distribution<int> idxDist(0, n - 1);
        std::vector<std::string> queries;
        queries.reserve(kQueries);
        for (int i = 0; i < kQueries; ++i) {
            if (i % 2 == 0) {
                queries.push_back("CLS" + padNum(idxDist(rng), 6));
            } else {
                queries.push_back("MISSING_" + std::to_string(i));
            }
        }

        double hashUs = measureAvgUs(3, [&]() {
            std::size_t hits = 0;
            for (const auto& q : queries) {
                if (core::findClass(reg, q).status == "FOUND") ++hits;
            }
            g_sink += hits;
        });

        // Naive linear scan baseline (scaled down on 100K to keep runtime crisp, extrapolated/averaged per query)
        int naiveQueries = (n >= 100000) ? 200 : kQueries;
        double naiveTotalUs = measureAvgUs(1, [&]() {
            std::size_t hits = 0;
            for (int q = 0; q < naiveQueries; ++q) {
                for (const auto& cls : reg.classes) {
                    if (cls.class_id == queries[q]) {
                        ++hits;
                        break;
                    }
                }
            }
            g_sink += hits;
        });

        double hashPerQuery = hashUs / static_cast<double>(kQueries);
        double naivePerQuery = naiveTotalUs / static_cast<double>(naiveQueries);
        std::cout << "  N=" << std::setw(6) << n << " | HashTable=" << std::fixed
                  << std::setprecision(3) << hashPerQuery << " us/query | NaiveScan="
                  << naivePerQuery << " us/query | Speedup=" << std::setprecision(1)
                  << (naivePerQuery / (hashPerQuery > 1e-6 ? hashPerQuery : 1e-6)) << "x\n";
    }
}

}  // namespace bench
