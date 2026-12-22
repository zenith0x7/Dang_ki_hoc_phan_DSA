#include <filesystem>
#include <iostream>

#include "bench_data_gen.h"
#include "persistence/CsvStore.h"

namespace bench {

// Bulk load (Muc 5.3 de bai): luu bo du lieu day du ra 5 tep CSV roi do thoi gian nap lai,
// gom doc tep, kiem tra EC03/EC29/EC30/EC32 va dung toan bo chi muc (bang bam, dayIndex, 2 Trie,
// hang cho). Moi moc chay 3 lan, lay trung binh.
void runBenchLoad() {
    std::cout << "\n=== BENCH LOAD & SAVE (CSV Persistence, bulk load) ===\n";
    for (int n : {10000, 100000}) {
        core::Registry reg;
        populateBulkDataset(reg, n, 101);
        long long enrollRows = 0;
        long long waitRows = 0;
        for (const auto& st : reg.students)
            enrollRows += static_cast<long long>(st.enrollments.size());
        for (const auto& cls : reg.classes) waitRows += static_cast<long long>(cls.waitlist.size());

        std::filesystem::path tmpDir =
            std::filesystem::temp_directory_path() / ("dsa_nhom3_bench_" + std::to_string(n));
        std::filesystem::remove_all(tmpDir);

        double saveUs = measureAvgUs(3, [&]() {
            auto sr = persistence::saveCsv(reg, tmpDir.string());
            g_sink += sr.ok ? 1 : 0;
        });

        persistence::LoadReport last;
        double loadUs = measureAvgUs(3, [&]() {
            core::Registry loaded;
            last = persistence::loadCsv(loaded, tmpDir.string());
            g_sink += static_cast<std::size_t>(last.classes_loaded);
        });
        std::filesystem::remove_all(tmpDir);

        std::cout << "  [LOAD] N=" << n << " | students=" << reg.students.size()
                  << " | enroll=" << enrollRows << " | wait=" << waitRows
                  << " | skipped=" << last.rows_skipped << " | saveCsv=" << std::fixed
                  << std::setprecision(1) << (saveUs / 1000.0)
                  << "ms | loadCsv=" << (loadUs / 1000.0)
                  << "ms | loadPerRecord=" << std::setprecision(3)
                  << loadUs / static_cast<double>(n + reg.students.size() + enrollRows + waitRows)
                  << "us\n";
        emit("csv", "save", n, saveUs);
        emit("csv", "load_and_index", n, loadUs);
        if (last.rows_skipped != 0) emit("csv", "rows_skipped_MISMATCH", n, last.rows_skipped);
    }
}

}  // namespace bench
