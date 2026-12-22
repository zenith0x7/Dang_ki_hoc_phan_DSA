#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "bench_data_gen.h"

namespace bench {

// MC1-L (tra lop) va MC1-S (tra sinh vien): bang bam so voi quet tuan tu mang ban ghi.
// Truy van tron 1/2 khoa ton tai, 1/2 khoa khong ton tai (quet het mang).
void runBenchMC1() {
    std::cout << "\n=== BENCH MC1 (HashTable vs Linear Scan, 10K / 30K / 100K) ===\n";
    const int kQueries = 2000;

    for (int n : {10000, 30000, 100000}) {  // 30K: thay ro buoc nhay do cache
        core::Registry reg;
        populateSyntheticClasses(reg, n, 800, 202);
        populateSyntheticStudents(reg, n);

        std::mt19937 rng(42);
        std::uniform_int_distribution<int> idxDist(0, n - 1);
        std::vector<std::string> classQ;
        std::vector<std::string> studentQ;
        for (int i = 0; i < kQueries; ++i) {
            bool hit = (i % 2 == 0);
            classQ.push_back(hit ? "CLS" + padNum(idxDist(rng), 6)
                                 : "MISSING_" + std::to_string(i));
            studentQ.push_back(hit ? "SV" + padNum(idxDist(rng), 8) : "SVX" + std::to_string(i));
        }
        // Quet tuan tu o 100K rat cham nen chi do 200 truy van dau, roi chia trung binh.
        int naiveQ = (n >= 100000) ? 200 : kQueries;

        double hashL = measureAvgUs(3,
                                    [&]() {
                                        for (const auto& q : classQ)
                                            g_sink += core::findClass(reg, q).status == "FOUND";
                                    }) /
                       kQueries;
        double naiveL = measureAvgUs(1,
                                     [&]() {
                                         for (int q = 0; q < naiveQ; ++q) {
                                             for (const auto& cls : reg.classes) {
                                                 if (cls.class_id == classQ[q]) {
                                                     ++g_sink;
                                                     break;
                                                 }
                                             }
                                         }
                                     }) /
                        naiveQ;
        double hashS = measureAvgUs(3,
                                    [&]() {
                                        for (const auto& q : studentQ)
                                            g_sink += core::findStudent(reg, q).status == "FOUND";
                                    }) /
                       kQueries;
        double naiveS = measureAvgUs(1,
                                     [&]() {
                                         for (int q = 0; q < naiveQ; ++q) {
                                             for (const auto& st : reg.students) {
                                                 if (st.student_id == studentQ[q]) {
                                                     ++g_sink;
                                                     break;
                                                 }
                                             }
                                         }
                                     }) /
                        naiveQ;

        std::cout << std::fixed << std::setprecision(3);
        std::cout << "  [MC1-L] N=" << n << " | HashTable=" << hashL << "us | NaiveScan=" << naiveL
                  << "us | Speedup=" << std::setprecision(1) << naiveL / hashL << "x\n";
        std::cout << std::setprecision(3);
        std::cout << "  [MC1-S] N=" << n << " | HashTable=" << hashS << "us | NaiveScan=" << naiveS
                  << "us | Speedup=" << std::setprecision(1) << naiveS / hashS << "x\n";
        emit("mc1", "class_hashtable", n, hashL);
        emit("mc1", "class_linear", n, naiveL);
        emit("mc1", "student_hashtable", n, hashS);
        emit("mc1", "student_linear", n, naiveS);
    }
}

}  // namespace bench
