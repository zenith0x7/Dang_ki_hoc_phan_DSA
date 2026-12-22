#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "bench_data_gen.h"
#include "persistence/CsvStore.h"

using namespace std;
using namespace core;
using namespace persistence;
namespace fs = filesystem;

namespace bench {

void runBenchLoad() {
    printSectionBanner("CSV PERSISTENCE BENCHMARK (saveCsv & loadCsv + build indices)");

    int dsQuyMo[2] = {10000, 100000};
    for (int k = 0; k < 2; k++) {
        int n = dsQuyMo[k];
        Registry reg;
        populateBulkDataset(reg, n, 101);

        fs::path tmpDir = fs::temp_directory_path() / ("dsa_nhom3_bench_" + to_string(n));
        fs::remove_all(tmpDir);

        vector<double> mauSave;
        vector<double> mauLoad;
        bool hopLe = true;

        for (int rep = 0; rep < 5; rep++) {
            double t0 = nowUs();
            SaveReport sr = saveCsv(reg, tmpDir.string());
            double t1 = nowUs();
            if (!sr.ok) hopLe = false;
            mauSave.push_back(t1 - t0);

            Registry loaded;
            double t2 = nowUs();
            LoadReport lr = loadCsv(loaded, tmpDir.string());
            double t3 = nowUs();
            if (!lr.ok || lr.rows_skipped != 0 || lr.classes_loaded != n) {
                hopLe = false;
            }
            g_sink += (size_t)lr.classes_loaded;
            mauLoad.push_back(t3 - t2);
        }
        fs::remove_all(tmpDir);

        Stats stSave = calcStats(mauSave);
        Stats stLoad = calcStats(mauLoad);

        cout << "\nN = " << n << " classes (" << reg.students.size() << " students)\n";
        cout << "Round-trip correctness: " << (hopLe ? "PASS" : "FAIL") << "\n\n";
        printTableHeader("ms");
        printTableRow("saveCsv (5 files)", stSave, 1, 0.001);
        printTableRow("loadCsv + build indices", stLoad, 1, 0.001);

        emit("csv", "save", n, stSave.medUs);
        emit("csv", "load_and_index", n, stLoad.medUs);
        if (!hopLe) emit("csv", "rows_skipped_MISMATCH", n, 1);
    }
}

}  // namespace bench
