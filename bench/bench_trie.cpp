#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "bench_data_gen.h"
#include "core/TextNormalizer.h"
#include "dsa/Algorithms.h"

namespace bench {

namespace {

using KeyId = std::pair<std::string, std::string>;  // (chuoi da chuan hoa, course_id)

// Doan [lo, hi) cac khoa bat dau bang p trong mang da sap: 2 lan tim nhi phan.
void prefixRange(const std::vector<KeyId>& arr, const std::string& p, std::size_t& lo,
                 std::size_t& hi) {
    lo = dsa::lowerBound(arr, p, [](const KeyId& e, const std::string& k) { return e.first < k; });
    hi = dsa::upperBound(arr, p, [](const std::string& k, const KeyId& e) {
        return e.first.compare(0, k.size(), k) > 0;
    });
}

// Phuong an doi chung cua D3: 2 mang sap (ma, ten) + tim nhi phan, tra dung ket qua nhu Trie:
// tong so mon khop (khong dem trung) va toi da K mon, nhom ma truoc, nhom ten sau.
int sortedArraysSuggest(const std::vector<KeyId>& ids, const std::vector<KeyId>& names,
                        const core::Registry& reg, const std::string& p, int k,
                        std::vector<std::string>& out) {
    std::size_t a0, a1, b0, b1;
    prefixRange(ids, p, a0, a1);
    prefixRange(names, p, b0, b1);
    // Dem phan giao tren doan ngan hon (cung chien luoc voi suggestCourses).
    int overlap = 0;
    if (a1 > a0 && b1 > b0) {
        if (a1 - a0 <= b1 - b0) {
            for (std::size_t i = a0; i < a1; ++i) {
                const auto& crs = reg.courses[*reg.courseIndex.find(ids[i].second)];
                if (!crs.norm_name.empty() && core::startsWith(crs.norm_name, p)) ++overlap;
            }
        } else {
            for (std::size_t i = b0; i < b1; ++i) {
                const auto& crs = reg.courses[*reg.courseIndex.find(names[i].second)];
                if (core::startsWith(crs.norm_id, p)) ++overlap;
            }
        }
    }
    out.clear();
    for (std::size_t i = a0; i < a1 && static_cast<int>(out.size()) < k; ++i)
        out.push_back(ids[i].second);
    for (std::size_t i = b0; i < b1 && static_cast<int>(out.size()) < k; ++i) {
        const auto& crs = reg.courses[*reg.courseIndex.find(names[i].second)];
        if (!core::startsWith(crs.norm_id, p)) out.push_back(names[i].second);
    }
    return static_cast<int>((a1 - a0) + (b1 - b0)) - overlap;
}

// Cach lam tho: quet ca danh muc, so tien to tren chuoi da chuan hoa san.
int naiveCount(const core::Registry& reg, const std::string& p) {
    int total = 0;
    for (const auto& c : reg.courses) {
        if (core::startsWith(c.norm_id, p) ||
            (!c.norm_name.empty() && core::startsWith(c.norm_name, p))) {
            ++total;
        }
    }
    return total;
}

}  // namespace

// YCDX4 theo D3 Muc 7.3: danh muc 10K / 100K mon co ten tieng Viet co dau, tien to dai 1/3/5/10,
// K = 10. So sanh 2 Trie (code that) voi 2 mang sap + tim nhi phan va quet tuyen tinh.
void runBenchTrie() {
    std::cout << "\n=== BENCH YCDX4 TRIE vs 2 Sorted Arrays + BinarySearch vs Naive Scan ===\n";
    static const char* kWords[] = {
        "Cấu",   "trúc", "dữ",   "liệu", "Giải",  "tích",  "Đại",  "số",    "Mạng", "máy",
        "tính",  "Hệ",   "điều", "hành", "Kỹ",    "thuật", "Lập",  "trình", "Trí",  "tuệ",
        "nhân",  "tạo",  "Cơ",   "sở",   "Vật",   "lý",    "Kinh", "tế",    "Xác",  "suất",
        "thống", "kê",   "An",   "toàn", "thông", "tin",   "Đồ",   "họa",   "Phân", "tán"};
    static const char* kHeads[] = {"DASA", "MATH", "NETW", "INPR", "ARIN", "DBSY", "PHYS", "ECON"};
    const int nWords = 40;

    for (int n : {10000, 100000}) {
        core::Registry reg;
        core::setConfig(reg, 10, 2, 1);
        std::mt19937 rng(4 + n);
        int made = 0;
        for (int i = 0; made < n; ++i) {
            core::Course c;
            c.course_id =
                std::string(kHeads[rng() % 8]) + padNum(static_cast<int>(rng() % 1000000), 6);
            int words = 2 + static_cast<int>(rng() % 4);
            for (int w = 0; w < words; ++w)
                c.course_name += std::string(w ? " " : "") + kWords[rng() % nWords];
            c.credits = 3;
            c.department_code = "FIT";
            if (core::addCourse(reg, c)) ++made;
        }
        std::vector<KeyId> ids, names;
        for (const auto& c : reg.courses) {
            ids.push_back({c.norm_id, c.course_id});
            if (!c.norm_name.empty()) names.push_back({c.norm_name, c.course_id});
        }
        auto byKey = [](const KeyId& a, const KeyId& b) {
            return a.first != b.first ? a.first < b.first : a.second < b.second;
        };
        dsa::mergeSort(ids, byKey);
        dsa::mergeSort(names, byKey);

        for (int len : {1, 3, 5, 10}) {
            std::vector<std::string> qs;
            for (int q = 0; q < 1000; ++q) {
                const auto& c = reg.courses[rng() % reg.courses.size()];
                const std::string& src = (q % 2 == 0) ? c.norm_id : c.norm_name;
                // Chuan hoa truoc (cat dau cach cuoi) de ca 3 cach nhan cung mot tien to.
                std::string pq =
                    core::normalizeSearch(src.substr(0, static_cast<std::size_t>(len)));
                if (!pq.empty()) qs.push_back(pq);
            }
            long long totalTrie = 0, totalArr = 0;
            double trieUs = measureAvgUs(3,
                                         [&]() {
                                             totalTrie = 0;
                                             for (const auto& q : qs)
                                                 totalTrie +=
                                                     core::suggestCourses(reg, q, 10).total_matches;
                                         }) /
                            static_cast<double>(qs.size());
            std::vector<std::string> out;
            double arrUs =
                measureAvgUs(
                    3,
                    [&]() {
                        totalArr = 0;
                        for (const auto& q : qs) {
                            // Lam du viec nhu suggestCourses: chuan hoa truy van va dung K muc ket
                            // qua.
                            std::string p = core::normalizeSearch(q);
                            totalArr += sortedArraysSuggest(ids, names, reg, p, 10, out);
                            std::vector<core::CourseSuggestionItem> items;
                            for (const auto& id : out) {
                                const core::Course& c = reg.courses[*reg.courseIndex.find(id)];
                                core::CourseSuggestionItem it;
                                it.course_id = c.course_id;
                                it.course_name = c.course_name;
                                it.credits = c.credits;
                                it.department_code = c.department_code;
                                it.open_class_count = c.open_class_count;
                                it.match_by = core::startsWith(c.norm_id, p) ? "ID" : "NAME";
                                items.push_back(std::move(it));
                            }
                            g_sink += items.size();
                        }
                    }) /
                static_cast<double>(qs.size());
            // Quet tho rat cham o 100K: chi do 100 truy van dau.
            long long totalNaive = 0;
            double naiveUs = measureAvgUs(1,
                                          [&]() {
                                              for (int q = 0; q < 100; ++q)
                                                  totalNaive += naiveCount(reg, qs[q]);
                                          }) /
                             100.0;
            long long trie100 = 0;
            for (int q = 0; q < 100; ++q)
                trie100 += core::suggestCourses(reg, qs[q], 10).total_matches;

            std::cout << "  [TRIE] N=" << n << " | len=" << len
                      << " | avgMatches=" << totalTrie / 1000 << " | Trie=" << std::fixed
                      << std::setprecision(2) << trieUs << "us | SortedArrays=" << arrUs
                      << "us | NaiveScan=" << naiveUs << "us | check="
                      << ((totalTrie == totalArr && trie100 == totalNaive) ? "OK" : "MISMATCH")
                      << "\n";
            const std::string key = "len" + std::to_string(len);
            emit("trie", key + "_trie", n, trieUs);
            emit("trie", key + "_two_arrays", n, arrUs);
            emit("trie", key + "_naive", n, naiveUs);
            if (!(totalTrie == totalArr && trie100 == totalNaive))
                emit("trie", key + "_MISMATCH", n, 0);
        }
    }
}

}  // namespace bench
