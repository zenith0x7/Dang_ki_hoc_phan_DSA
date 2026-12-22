#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "bench_data_gen.h"

using namespace std;
using namespace core;

namespace bench {

void runBenchMC1() {
    printSectionBanner("MC1 EXACT LOOKUP BENCHMARK (HashTable vs Linear Scan, us/query)");
    int soTruyVan = 2000;
    int dsQuyMo[3] = {10000, 30000, 100000};

    for (int k = 0; k < 3; k++) {
        int n = dsQuyMo[k];
        Registry reg;
        populateSyntheticClasses(reg, n, 800, 202);
        populateSyntheticStudents(reg, n);

        int rng = 42;
        vector<string> truyVanLop;
        vector<string> truyVanSV;
        for (int i = 0; i < soTruyVan; i++) {
            int chiSo = nextRand(rng) % n;
            if (i % 2 == 0) {
                truyVanLop.push_back("CLS" + padNum(chiSo, 6));
                truyVanSV.push_back("SV" + padNum(chiSo, 8));
            } else {
                truyVanLop.push_back("MISSING_" + to_string(i));
                truyVanSV.push_back("SVX_" + to_string(i));
            }
        }

        int soTruyVanQuet = (n >= 100000) ? 200 : 500;
        vector<double> mauHashLop, mauQuetLop, mauHashSV, mauQuetSV;
        bool khopKetQua = true;

        for (int rep = 0; rep < 5; rep++) {
            int demHashLop = 0;
            double t0 = nowUs();
            for (int i = 0; i < soTruyVan; i++) {
                if (findClass(reg, truyVanLop[i]).status == "FOUND") demHashLop++;
            }
            double t1 = nowUs();
            mauHashLop.push_back((t1 - t0) / soTruyVan);

            int demQuetLop = 0;
            double t2 = nowUs();
            for (int q = 0; q < soTruyVanQuet; q++) {
                for (size_t j = 0; j < reg.classes.size(); j++) {
                    if (reg.classes[j].class_id == truyVanLop[q]) {
                        demQuetLop++;
                        break;
                    }
                }
            }
            double t3 = nowUs();
            mauQuetLop.push_back((t3 - t2) / soTruyVanQuet);

            int demHashDau = 0;
            for (int q = 0; q < soTruyVanQuet; q++) {
                if (findClass(reg, truyVanLop[q]).status == "FOUND") demHashDau++;
            }
            if (demHashDau != demQuetLop) khopKetQua = false;

            int demHashSV = 0;
            double t4 = nowUs();
            for (int i = 0; i < soTruyVan; i++) {
                if (findStudent(reg, truyVanSV[i]).status == "FOUND") demHashSV++;
            }
            double t5 = nowUs();
            mauHashSV.push_back((t5 - t4) / soTruyVan);

            int demQuetSV = 0;
            double t6 = nowUs();
            for (int q = 0; q < soTruyVanQuet; q++) {
                for (size_t j = 0; j < reg.students.size(); j++) {
                    if (reg.students[j].student_id == truyVanSV[q]) {
                        demQuetSV++;
                        break;
                    }
                }
            }
            double t7 = nowUs();
            mauQuetSV.push_back((t7 - t6) / soTruyVanQuet);

            g_sink += (size_t)(demHashLop + demHashSV + demQuetSV);
        }

        Stats stHashL = calcStats(mauHashLop);
        Stats stQuetL = calcStats(mauQuetLop);
        Stats stHashS = calcStats(mauHashSV);
        Stats stQuetS = calcStats(mauQuetSV);

        cout << "\nN = " << n << "\n";
        cout << "Lookup correctness: " << (khopKetQua ? "PASS" : "FAIL")
             << "  (Class speedup: " << fixed << setprecision(0)
             << (stQuetL.medUs / (stHashL.medUs > 1e-6 ? stHashL.medUs : 1e-6)) << "x)\n\n";
        printTableHeader("us");
        printTableRow("Class   - HashTable", stHashL, 3);
        printTableRow("Class   - Linear Scan", stQuetL, 3);
        printTableRow("Student - HashTable", stHashS, 3);
        printTableRow("Student - Linear Scan", stQuetS, 3);

        emit("mc1", "class_hashtable", n, stHashL.medUs);
        emit("mc1", "class_linear", n, stQuetL.medUs);
        emit("mc1", "student_hashtable", n, stHashS.medUs);
        emit("mc1", "student_linear", n, stQuetS.medUs);
    }
}

}  // namespace bench
