#include <filesystem>
#include <iostream>

#include "bench_data_gen.h"
#include "persistence/CsvStore.h"

namespace bench {

void runBenchLoad() {
    std::cout << "\n=== BENCH LOAD & SAVE (CSV Persistence) ===\n";
    for (int n : {1000, 10000}) {
        core::Registry reg;
        double buildUs = measureAvgUs(1, [&]() { populateSyntheticClasses(reg, n, 800, 101); });

        std::filesystem::path tmpDir =
            std::filesystem::temp_directory_path() / ("dsa_nhom3_bench_" + std::to_string(n));
        std::filesystem::remove_all(tmpDir);

        double saveUs = measureAvgUs(1, [&]() {
            auto sr = persistence::saveCsv(reg, tmpDir.string());
            g_sink += sr.ok ? 1 : 0;
        });

        core::Registry loaded;
        double loadUs = measureAvgUs(1, [&]() {
            auto lr = persistence::loadCsv(loaded, tmpDir.string());
            g_sink += static_cast<std::size_t>(lr.classes_loaded);
        });

        std::filesystem::remove_all(tmpDir);
        std::cout << "  N=" << std::setw(6) << n << " classes | build+index=" << std::fixed
                  << std::setprecision(1) << (buildUs / 1000.0) << " ms | saveCsv="
                  << (saveUs / 1000.0) << " ms | loadCsv=" << (loadUs / 1000.0) << " ms\n";
    }
}

}  // namespace bench
