#include <iostream>
#include <string>
#include <vector>

#include "bench_data_gen.h"
#include "dsa/Waitlist.h"

namespace bench {

void runBenchWaitlist() {
    std::cout << "\n=== BENCH WAITLIST (Pool DLL + HashTable vs Naive Vector, 1K / 10K / 100K) ===\n";
    for (int m : {1000, 10000, 100000}) {
        dsa::Waitlist wl;
        wl.reserve(static_cast<std::size_t>(m));
        std::vector<dsa::WaitListEntry> vec;
        vec.reserve(static_cast<std::size_t>(m));

        for (int i = 0; i < m; ++i) {
            std::string sid = "SV" + padNum(i, 6);
            wl.wlPushBack(sid, i + 1, "2026-12-20T08:00:00");
            vec.push_back(dsa::WaitListEntry{sid, i + 1, "2026-12-20T08:00:00"});
        }

        std::string midId = "SV" + padNum(m / 2, 6);
        double rankUs = measureAvgUs(5, [&]() { g_sink += static_cast<std::size_t>(wl.wlRank(midId)); });

        // Measure 500 removals from middle on Waitlist vs naive vector (capped for speed at 100K)
        int ops = (m >= 100000) ? 200 : 500;
        double wlRemoveUs = measureAvgUs(1, [&]() {
            dsa::WaitListEntry out;
            for (int k = 0; k < ops; ++k) {
                std::string target = "SV" + padNum(m / 4 + k, 6);
                if (wl.wlRemove(target, &out)) g_sink += static_cast<std::size_t>(out.seq_no);
            }
        }) / static_cast<double>(ops);

        double vecRemoveUs = measureAvgUs(1, [&]() {
            for (int k = 0; k < ops; ++k) {
                std::string target = "SV" + padNum(m / 4 + k, 6);
                for (std::size_t i = 0; i < vec.size(); ++i) {
                    if (vec[i].student_id == target) {
                        vec.erase(vec.begin() + static_cast<std::ptrdiff_t>(i));
                        break;
                    }
                }
            }
            g_sink += vec.size();
        }) / static_cast<double>(ops);

        double popUs = measureAvgUs(1, [&]() {
            dsa::WaitListEntry out;
            for (int k = 0; k < ops; ++k) {
                if (wl.wlPopFront(out)) g_sink += static_cast<std::size_t>(out.seq_no);
            }
        }) / static_cast<double>(ops);

        std::cout << "  m=" << std::setw(6) << m << " | wlRank(mid)=" << std::fixed
                  << std::setprecision(2) << rankUs << " us | wlPopFront=" << std::setprecision(3)
                  << popUs << " us | wlRemove=" << wlRemoveUs
                  << " us | NaiveVecErase=" << std::setprecision(1) << vecRemoveUs << " us\n";
    }
}

}  // namespace bench
