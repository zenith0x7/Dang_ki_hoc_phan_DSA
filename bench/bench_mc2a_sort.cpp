#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "bench_data_gen.h"
#include "dsa/Algorithms.h"

using namespace std;
using namespace dsa;
using namespace core;

namespace bench {

struct NguocThuTuLop {
    const Registry* reg;
    bool operator()(int a, int b) const {
        ClassSlotComparator xuoi{reg};
        return xuoi(b, a);
    }
};

struct TruyVanLoc {
    int minTC;
    int maxTC;
    int thu;
    string khoa;
};

static Stats doSapXep5Lan(const vector<int>& mauGoc, const Registry& reg, bool& dungThuTu) {
    ClassSlotComparator boSoSanh{&reg};
    vector<int> chuan = mauGoc;
    stable_sort(chuan.begin(), chuan.end(), boSoSanh);

    vector<double> mauDo;
    for (int rep = 0; rep < 5; rep++) {
        vector<int> banSao = mauGoc;
        double t0 = nowUs();
        mergeSort(banSao, boSoSanh);
        double t1 = nowUs();
        mauDo.push_back(t1 - t0);
        if (rep == 0 && banSao != chuan) {
            dungThuTu = false;
        }
        g_sink += (size_t)banSao[0];
    }
    return calcStats(mauDo);
}

static Stats doStableSortChuan5Lan(const vector<int>& mauGoc, const Registry& reg) {
    ClassSlotComparator boSoSanh{&reg};
    vector<double> mauDo;
    for (int rep = 0; rep < 5; rep++) {
        vector<int> banSao = mauGoc;
        double t0 = nowUs();
        stable_sort(banSao.begin(), banSao.end(), boSoSanh);
        double t1 = nowUs();
        mauDo.push_back(t1 - t0);
        g_sink += (size_t)banSao[0];
    }
    return calcStats(mauDo);
}

void runBenchMC2aSort() {
    printSectionBanner("MERGE SORT BENCHMARK (MS1-MS4 index arrays, 5 repetitions)");

    int dsQuyMoSort[3] = {1000, 10000, 100000};
    for (int k = 0; k < 3; k++) {
        int n = dsQuyMoSort[k];
        Registry reg1, reg2;
        populateSyntheticClasses(reg1, n, 800, 25162136 + n);
        reg2 = reg1;

        int rng = 77 + n;
        for (int i = 0; i < n; i++) {
            int r = nextRand(rng) % 100;
            if (r < 70) {
                reg2.classes[i].enrolled_count = reg2.classes[i].max_capacity;
            } else {
                reg2.classes[i].enrolled_count = 75 - (1 + (nextRand(rng) % 75));
            }
        }

        vector<int> ms1(n), ms2(n);
        for (int i = 0; i < n; i++) {
            ms1[i] = i;
            ms2[i] = i;
        }
        vector<int> ms3 = ms1;
        sort(ms3.begin(), ms3.end(), NguocThuTuLop{&reg1});

        vector<int> ms4 = ms1;
        sort(ms4.begin(), ms4.end(), ClassSlotComparator{&reg1});

        bool dung = true;
        Stats st1 = doSapXep5Lan(ms1, reg1, dung);
        Stats st2 = doSapXep5Lan(ms2, reg2, dung);
        Stats st3 = doSapXep5Lan(ms3, reg1, dung);
        Stats st4 = doSapXep5Lan(ms4, reg1, dung);
        Stats stStd = doStableSortChuan5Lan(ms1, reg1);

        cout << "\nN = " << n << "\n";
        cout << "Ordering correctness: " << (dung ? "PASS" : "FAIL") << "\n\n";
        printTableHeader("us");
        printTableRow("MS1 Random slots", st1, 1);
        printTableRow("MS2 70% Zero slots", st2, 1);
        printTableRow("MS3 Reverse sorted", st3, 1);
        printTableRow("MS4 Already sorted", st4, 1);
        printTableRow("std::stable_sort (MS1)", stStd, 1);

        emit("sort", "MS1_random_merge", n, st1.medUs);
        emit("sort", "MS1_random_std_stable", n, stStd.medUs);
        emit("sort", "MS2_70pct_zero_merge", n, st2.medUs);
        emit("sort", "MS3_ascending_merge", n, st3.medUs);
        emit("sort", "MS4_descending_merge", n, st4.medUs);
        if (!dung) emit("sort", "order_MISMATCH", n, 0);
    }

    printSectionBanner("MC2(a) FILTER BENCHMARK (BinarySearch+MergeSort vs Linear Scan)");
    const char* depts[6] = {"FIT", "MATH", "PHYS", "MECH", "ELEC", "ECON"};
    int dsQuyMoLoc[2] = {10000, 100000};

    for (int k = 0; k < 2; k++) {
        int n = dsQuyMoLoc[k];
        Registry reg;
        populateSyntheticClasses(reg, n, 800, 303 + n);

        Stats stIdx[2], stQuet[2];
        bool khopTatCa = true;

        for (int coKhoa = 0; coKhoa < 2; coKhoa++) {
            int rng = 50 + coKhoa;
            vector<TruyVanLoc> dsTV;
            int soTV = 60;
            for (int i = 0; i < soTV; i++) {
                TruyVanLoc tv;
                tv.minTC = 1 + (nextRand(rng) % 5);
                tv.maxTC = tv.minTC + (nextRand(rng) % (6 - tv.minTC));
                tv.thu = 2 + (nextRand(rng) % 7);
                tv.khoa = coKhoa ? depts[nextRand(rng) % 6] : "";
                dsTV.push_back(tv);
            }

            vector<double> mauIdx, mauQuet;
            for (int rep = 0; rep < 5; rep++) {
                long long tongIdx = 0;
                double t0 = nowUs();
                for (int i = 0; i < soTV; i++) {
                    FilterResult r = filterClasses(reg, dsTV[i].minTC, dsTV[i].maxTC, dsTV[i].thu, dsTV[i].khoa);
                    tongIdx += (long long)r.items.size();
                }
                double t1 = nowUs();
                mauIdx.push_back((t1 - t0) / soTV);

                long long tongQuet = 0;
                double t2 = nowUs();
                for (int i = 0; i < soTV; i++) {
                    vector<int> khop;
                    for (int idx = 0; idx < (int)reg.classes.size(); idx++) {
                        const ClassSection& cls = reg.classes[idx];
                        if (cls.schedule.day != dsTV[i].thu) continue;
                        const Course& crs = reg.courses[*reg.courseIndex.find(cls.course_id)];
                        if (crs.credits < dsTV[i].minTC || crs.credits > dsTV[i].maxTC) continue;
                        if (!dsTV[i].khoa.empty() && crs.department_code != dsTV[i].khoa) continue;
                        khop.push_back(idx);
                    }
                    mergeSort(khop, ClassSlotComparator{&reg});
                    vector<ClassView> views;
                    for (size_t j = 0; j < khop.size(); j++) {
                        views.push_back(buildClassView(reg, khop[j]));
                    }
                    tongQuet += (long long)views.size();
                }
                double t3 = nowUs();
                mauQuet.push_back((t3 - t2) / soTV);

                if (tongIdx != tongQuet) khopTatCa = false;
                g_sink += (size_t)tongIdx;
            }
            stIdx[coKhoa] = calcStats(mauIdx);
            stQuet[coKhoa] = calcStats(mauQuet);

            string tag = coKhoa ? "with_dept" : "no_dept";
            emit("mc2a", "indexed_" + tag, n, stIdx[coKhoa].medUs);
            emit("mc2a", "naive_" + tag, n, stQuet[coKhoa].medUs);
            if (!khopTatCa) emit("mc2a", tag + "_MISMATCH", n, 0);
        }

        cout << "\nN = " << n << "\n";
        cout << "Filter correctness: " << (khopTatCa ? "PASS" : "FAIL")
             << "  (Dept speedup: " << fixed << setprecision(2)
             << (stQuet[1].medUs / (stIdx[1].medUs > 1e-6 ? stIdx[1].medUs : 1e-6)) << "x)\n\n";
        printTableHeader("us");
        printTableRow("Indexed (no dept)", stIdx[0], 1);
        printTableRow("Linear Scan (no dept)", stQuet[0], 1);
        printTableRow("Indexed (with dept)", stIdx[1], 1);
        printTableRow("Linear Scan (with dept)", stQuet[1], 1);
    }
}

}  // namespace bench
