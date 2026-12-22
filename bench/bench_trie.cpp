#include <iostream>
#include <string>
#include <vector>

#include "bench_data_gen.h"
#include "core/TextNormalizer.h"
#include "dsa/Algorithms.h"

using namespace std;
using namespace dsa;
using namespace core;

namespace bench {

struct KhoaMa {
    string khoa;
    string courseId;
};

static bool nhoHonKhoaMa(const KhoaMa& a, const KhoaMa& b) {
    if (a.khoa != b.khoa) return a.khoa < b.khoa;
    return a.courseId < b.courseId;
}

static bool phanTuNhoHonTienTo(const KhoaMa& e, const string& p) {
    return e.khoa < p;
}

static bool tienToNhoHonPhanTu(const string& p, const KhoaMa& e) {
    return e.khoa.compare(0, p.size(), p) > 0;
}

static int goiYHaiMangSap(const vector<KhoaMa>& dsMa, const vector<KhoaMa>& dsTen,
                          const Registry& reg, const string& p, int k, vector<string>& out) {
    size_t a0 = lowerBound(dsMa, p, phanTuNhoHonTienTo);
    size_t a1 = upperBound(dsMa, p, tienToNhoHonPhanTu);
    size_t b0 = lowerBound(dsTen, p, phanTuNhoHonTienTo);
    size_t b1 = upperBound(dsTen, p, tienToNhoHonPhanTu);

    int trungNhau = 0;
    if (a1 > a0 && b1 > b0) {
        if (a1 - a0 <= b1 - b0) {
            for (size_t i = a0; i < a1; i++) {
                const Course& crs = reg.courses[*reg.courseIndex.find(dsMa[i].courseId)];
                if (!crs.norm_name.empty() && startsWith(crs.norm_name, p)) trungNhau++;
            }
        } else {
            for (size_t i = b0; i < b1; i++) {
                const Course& crs = reg.courses[*reg.courseIndex.find(dsTen[i].courseId)];
                if (startsWith(crs.norm_id, p)) trungNhau++;
            }
        }
    }

    out.clear();
    for (size_t i = a0; i < a1 && (int)out.size() < k; i++) {
        out.push_back(dsMa[i].courseId);
    }
    for (size_t i = b0; i < b1 && (int)out.size() < k; i++) {
        const Course& crs = reg.courses[*reg.courseIndex.find(dsTen[i].courseId)];
        if (!startsWith(crs.norm_id, p)) out.push_back(dsTen[i].courseId);
    }
    return (int)((a1 - a0) + (b1 - b0)) - trungNhau;
}

static int demQuetTuyenTinh(const Registry& reg, const string& p) {
    int tong = 0;
    for (size_t i = 0; i < reg.courses.size(); i++) {
        const Course& c = reg.courses[i];
        if (startsWith(c.norm_id, p) || (!c.norm_name.empty() && startsWith(c.norm_name, p))) {
            tong++;
        }
    }
    return tong;
}

void runBenchTrie() {
    printSectionBanner("YCDX4 PREFIX SEARCH BENCHMARK (Trie vs Sorted Arrays vs Linear)");

    const char* tuTiengViet[24] = {
        "Cấu", "trúc", "dữ", "liệu", "Giải", "tích", "Đại", "số",
        "Mạng", "máy", "tính", "Hệ", "điều", "hành", "Kỹ", "thuật",
        "Lập", "trình", "Trí", "tuệ", "nhân", "tạo", "Cơ", "sở"
    };
    const char* dauMa[8] = {"DASA", "MATH", "NETW", "INPR", "ARIN", "DBSY", "PHYS", "ECON"};

    int dsQuyMo[2] = {10000, 100000};
    int dsDoDai[3] = {1, 3, 5};

    for (int k = 0; k < 2; k++) {
        int n = dsQuyMo[k];
        Registry reg;
        setConfig(reg, 10, 2, 1);

        int rng = 400 + n;
        int daTao = 0;
        while (daTao < n) {
            Course c;
            c.course_id = string(dauMa[nextRand(rng) % 8]) + padNum(daTao, 6);
            int soTu = 2 + (nextRand(rng) % 3);
            for (int w = 0; w < soTu; w++) {
                if (w > 0) c.course_name += " ";
                c.course_name += tuTiengViet[nextRand(rng) % 24];
            }
            c.credits = 3;
            c.department_code = "FIT";
            if (addCourse(reg, c)) daTao++;
        }

        vector<KhoaMa> dsMa, dsTen;
        for (size_t i = 0; i < reg.courses.size(); i++) {
            KhoaMa km1;
            km1.khoa = reg.courses[i].norm_id;
            km1.courseId = reg.courses[i].course_id;
            dsMa.push_back(km1);

            if (!reg.courses[i].norm_name.empty()) {
                KhoaMa km2;
                km2.khoa = reg.courses[i].norm_name;
                km2.courseId = reg.courses[i].course_id;
                dsTen.push_back(km2);
            }
        }
        mergeSort(dsMa, nhoHonKhoaMa);
        mergeSort(dsTen, nhoHonKhoaMa);

        Stats stTrie[3], stArr[3], stNaive[3];
        bool khopTatCa = true;

        for (int idxLen = 0; idxLen < 3; idxLen++) {
            int len = dsDoDai[idxLen];
            vector<string> dsTV;
            for (int q = 0; q < 200; q++) {
                const Course& c = reg.courses[nextRand(rng) % (int)reg.courses.size()];
                const string& nguon = (q % 2 == 0) ? c.norm_id : c.norm_name;
                string pq = normalizeSearch(nguon.substr(0, (size_t)len));
                if (!pq.empty()) dsTV.push_back(pq);
            }

            int soTVQuet = (n >= 100000) ? 40 : 100;
            vector<double> mauTrie, mauArr, mauNaive;

            for (int rep = 0; rep < 5; rep++) {
                long long tongTrie = 0;
                double t0 = nowUs();
                for (size_t q = 0; q < dsTV.size(); q++) {
                    tongTrie += suggestCourses(reg, dsTV[q], 10).total_matches;
                }
                double t1 = nowUs();
                mauTrie.push_back((t1 - t0) / (double)dsTV.size());

                long long tongArr = 0;
                vector<string> out;
                double t2 = nowUs();
                for (size_t q = 0; q < dsTV.size(); q++) {
                    string p = normalizeSearch(dsTV[q]);
                    tongArr += goiYHaiMangSap(dsMa, dsTen, reg, p, 10, out);
                }
                double t3 = nowUs();
                mauArr.push_back((t3 - t2) / (double)dsTV.size());

                long long tongNaive = 0;
                double t4 = nowUs();
                for (int q = 0; q < soTVQuet; q++) {
                    tongNaive += demQuetTuyenTinh(reg, dsTV[q]);
                }
                double t5 = nowUs();
                mauNaive.push_back((t5 - t4) / soTVQuet);

                if (tongTrie != tongArr) khopTatCa = false;
                g_sink += (size_t)(tongTrie + tongNaive);
            }

            stTrie[idxLen] = calcStats(mauTrie);
            stArr[idxLen] = calcStats(mauArr);
            stNaive[idxLen] = calcStats(mauNaive);

            string key = "len" + to_string(len);
            emit("trie", key + "_trie", n, stTrie[idxLen].medUs);
            emit("trie", key + "_two_arrays", n, stArr[idxLen].medUs);
            emit("trie", key + "_naive", n, stNaive[idxLen].medUs);
        }

        cout << "\nN = " << n << " courses\n";
        cout << "Prefix count correctness: " << (khopTatCa ? "PASS" : "FAIL") << "\n\n";
        printTableHeader("us");
        for (int idxLen = 0; idxLen < 3; idxLen++) {
            string lb = "len=" + to_string(dsDoDai[idxLen]);
            printTableRow("Trie         (" + lb + ")", stTrie[idxLen], 2);
            printTableRow("SortedArrays (" + lb + ")", stArr[idxLen], 2);
            printTableRow("Linear Scan  (" + lb + ")", stNaive[idxLen], 2);
        }
    }
}

}  // namespace bench
