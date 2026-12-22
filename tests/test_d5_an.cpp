#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "core/Registry.h"
#include "core/TextNormalizer.h"
#include "dsa/HashTable.h"
#include "dsa/Trie.h"
#include "test_common.h"

using namespace std;
using namespace dsa;
using namespace core;
using namespace testutil;

struct NhomChu {
    const char* chuCoDau;
    char goc;
    int soLuong;
};

struct MonMau {
    string id;
    string normId;
    string normName;
};

bool xepTheoMa(const MonMau& x, const MonMau& y) {
    if (x.normId != y.normId) return x.normId < y.normId;
    return x.id < y.id;
}

bool xepTheoTen(const MonMau& x, const MonMau& y) {
    if (x.normName != y.normName) return x.normName < y.normName;
    return x.id < y.id;
}

void testEveryVietnameseLetterNFCAndNFD() {
    NhomChu bang[7] = {
        {"à á ả ã ạ ă ằ ắ ẳ ẵ ặ â ầ ấ ẩ ẫ ậ À Á Ả Ã Ạ Ă Ằ Ắ Ẳ Ẵ Ặ Â Ầ Ấ Ẩ Ẫ Ậ", 'a', 34},
        {"đ Đ", 'd', 2},
        {"è é ẻ ẽ ẹ ê ề ế ể ễ ệ È É Ẻ Ẽ Ẹ Ê Ề Ế Ể Ễ Ệ", 'e', 22},
        {"ì í ỉ ĩ ị Ì Í Ỉ Ĩ Ị", 'i', 10},
        {"ò ó ỏ õ ọ ô ồ ổ ỗ ộ ố ơ ờ ớ ở ỡ ợ Ò Ó Ỏ Õ Ọ Ô Ồ Ố Ổ Ỗ Ộ Ơ Ờ Ớ Ở Ỡ Ợ", 'o', 34},
        {"ù ú ủ ũ ụ ư ừ ứ ử ữ ự Ù Ú Ủ Ũ Ụ Ư Ừ Ứ Ử Ữ Ự", 'u', 22},
        {"ỳ ý ỷ ỹ ỵ Ỳ Ý Ỷ Ỹ Ỵ", 'y', 10}
    };

    int tong = 0;
    for (int g = 0; g < 7; g++) {
        string kq = normalizeSearch(bang[g].chuCoDau);
        int dem = 0;
        bool dung = true;
        for (size_t i = 0; i < kq.size(); i++) {
            if (kq[i] == ' ') continue;
            dem++;
            if (kq[i] != bang[g].goc) dung = false;
        }
        CHECK(dung);
        CHECK_EQ(dem, bang[g].soLuong);
        tong += dem;
    }
    CHECK_EQ(tong, 134);

    string nfc = "Trí tuệ nhân tạo";
    string nfd = string("Tri\xCC\x81 tue\xCC\xA3\xCC\x82 nha\xCC\x82n ta\xCC\xA3o");
    CHECK_EQ(normalizeSearch(nfc), string("tri tue nhan tao"));
    CHECK_EQ(normalizeSearch(nfd), normalizeSearch(nfc));
}

void testNormalizeWhitespaceAndBrokenInput() {
    CHECK_EQ(normalizeSearch("\tCấu\r\n  trúc\n"), string("cau truc"));

    string nbsp1 = string("Cấu") + "\xC2\xA0" + string("trúc");
    string nbsp2 = string("\xC2\xA0\xC2\xA0") + "abc" + "\xC2\xA0";
    CHECK_EQ(normalizeSearch(nbsp1), string("cau truc"));
    CHECK_EQ(normalizeSearch(nbsp2), string("abc"));

    string bom = string("\xEF\xBB\xBF") + "Giải tích";
    CHECK_EQ(normalizeSearch(bom), string("giai tich"));
    CHECK_EQ(normalizeSearch("\xCC\x81\xCC\x80\xCC\xA3"), string(""));

    string cat1 = string("ab") + "\xC3";
    string cat2 = string("x") + "\xE1\xBA";
    string r1 = normalizeSearch(cat1);
    string r2 = normalizeSearch(cat2);
    CHECK(r1.size() <= cat1.size());
    CHECK(r2.size() <= cat2.size());
    CHECK_EQ(r1.substr(0, 2), string("ab"));

    string daChuan = normalizeSearch("  Đại  Số  ");
    CHECK_EQ(normalizeSearch(daChuan), daChuan);
}

void testPrefixTrieInvariants() {
    PrefixTrie t;
    CHECK(t.insert("cau truc", "C1"));
    CHECK(t.insert("cau truc", "C0"));
    CHECK(!t.insert("cau truc", "C1"));
    CHECK(!t.insert("", "C9"));
    CHECK(t.insert("cau", "C2"));
    CHECK(t.insert("co so", "C3"));
    CHECK(t.insert("dai so", "C4"));

    CHECK_EQ(t.countPrefix(""), 5);
    CHECK_EQ(t.countPrefix("c"), 4);
    CHECK_EQ(t.countPrefix("ca"), 3);
    CHECK_EQ(t.countPrefix("cau truc"), 2);
    CHECK_EQ(t.countPrefix("z"), 0);

    vector<string> out;
    t.collectPrefix("c", 10, out);
    CHECK_EQ((int)out.size(), 4);
    if (out.size() == 4) {
        CHECK_EQ(out[0], string("C2"));
        CHECK_EQ(out[1], string("C0"));
        CHECK_EQ(out[2], string("C1"));
        CHECK_EQ(out[3], string("C3"));
    }

    HashTable<bool> boQua(8);
    boQua.insertOrAssign("C2", true);
    boQua.insertOrAssign("C0", true);
    out.clear();
    t.collectPrefix("c", 2, out, &boQua);
    CHECK_EQ((int)out.size(), 2);
    if (out.size() == 2) {
        CHECK_EQ(out[0], string("C1"));
        CHECK_EQ(out[1], string("C3"));
    }

    t.clear();
    CHECK_EQ(t.countPrefix(""), 0);
}

void testTrieRandomCountAgainstScan() {
    PrefixTrie t;
    vector<string> dsKhoa;

    for (int i = 0; i < 300; i++) {
        int len = 1 + (i % 5);
        string k = "";
        int x = i * 17 + 5;
        for (int j = 0; j < len; j++) {
            k += (char)('a' + (x % 3));
            x = x / 3 + j + 1;
        }
        dsKhoa.push_back(k);
        t.insert(k, "M" + to_string(i));
    }

    const char* mau[6] = {"a", "b", "ab", "abc", "cccc", "z"};
    int sai = 0;
    for (int m = 0; m < 6; m++) {
        string p = mau[m];
        int dem = 0;
        for (size_t i = 0; i < dsKhoa.size(); i++) {
            if (startsWith(dsKhoa[i], p)) dem++;
        }
        vector<string> layHet;
        t.collectAllPrefix(p, layHet);
        if (t.countPrefix(p) != dem || (int)layHet.size() != dem) sai++;
    }
    CHECK_EQ(sai, 0);
}

void testEC33Boundaries() {
    Registry reg;
    setConfig(reg, 0, 2, 1);
    addCourse(reg, makeCourse("AAA01", string(50, 'a'), 3, "FIT"));

    CHECK_EQ(suggestCourses(reg, string(50, 'a'), 10).status, string("OK"));
    CHECK_EQ(suggestCourses(reg, string(51, 'a'), 10).status, string("INVALID_PREFIX"));
    CHECK_EQ(suggestCourses(reg, "\xCC\x81\xCC\x80", 10).status, string("INVALID_PREFIX"));
    CHECK_EQ(suggestCourses(reg, " ", 99).status, string("INVALID_PREFIX"));
    CHECK_EQ(suggestCourses(reg, "aaa", 1).status, string("OK"));
    CHECK_EQ(suggestCourses(reg, "aaa", 50).status, string("OK"));
    CHECK_EQ(suggestCourses(reg, "aaa", -1).status, string("INVALID_LIMIT"));

    addCourse(reg, makeCourse("MATH01", "Đại số", 3, "MATH"));
    PrefixSearchResult a = suggestCourses(reg, "Đại", 10);
    PrefixSearchResult b = suggestCourses(reg, string("Đa\xCC\xA3i"), 10);
    CHECK_EQ(a.total_matches, 1);
    CHECK_EQ(b.total_matches, 1);
    CHECK_EQ(a.query_normalized, b.query_normalized);
}

void testEC35GroupAFillsLimit() {
    Registry reg;
    setConfig(reg, 0, 2, 1);

    for (int i = 0; i < 12; i++) {
        string ma = "NET" + string(i < 10 ? "0" : "") + to_string(i);
        string ten = (i < 3) ? ("Net programming " + to_string(i)) : ("Lap trinh " + to_string(i));
        addCourse(reg, makeCourse(ma, ten, 3, "FIT"));
    }
    for (int i = 0; i < 5; i++) {
        addCourse(reg, makeCourse("WEB0" + to_string(i), "Network basics " + to_string(i), 3, "FIT"));
    }

    PrefixSearchResult r1 = suggestCourses(reg, "net", 10);
    CHECK_EQ(r1.status, string("OK"));
    CHECK_EQ(r1.total_matches, 17);
    CHECK_EQ(r1.returned_count, 10);
    CHECK_EQ(r1.remaining, 7);
    for (size_t i = 0; i < r1.items.size(); i++) {
        CHECK_EQ(r1.items[i].match_by, string("ID"));
    }

    PrefixSearchResult r2 = suggestCourses(reg, "net", 15);
    CHECK_EQ(r2.returned_count, 15);
    CHECK_EQ(r2.remaining, 2);
    if (r2.items.size() == 15) {
        CHECK_EQ(r2.items[11].course_id, string("NET11"));
        CHECK_EQ(r2.items[12].match_by, string("NAME"));
        CHECK_EQ(r2.items[12].course_id, string("WEB00"));
    }
}

void testYCDX4DifferentialRandom() {
    const char* tu[8] = {"Cấu trúc", "Dữ liệu", "Đại số", "Giải tích",
                         "Mạng máy tính", "Cơ sở", "Data", "Network"};
    const char* maDau[5] = {"DASA", "DATA", "NETW", "MATH", "COMP"};

    Registry reg;
    setConfig(reg, 0, 2, 1);
    vector<MonMau> dsMon;

    for (int i = 0; i < 120; i++) {
        string ma = string(maDau[i % 5]) + to_string(100 + i);
        string ten = string(tu[i % 8]) + " " + string(tu[(i * 3) % 8]);
        if (i % 15 == 0) ten = "";
        if (addCourse(reg, makeCourse(ma, ten, 3, "FIT"))) {
            Course& c = reg.courses.back();
            MonMau m;
            m.id = c.course_id;
            m.normId = c.norm_id;
            m.normName = c.norm_name;
            dsMon.push_back(m);
        }
    }

    const char* dsTV[10] = {"da", "dasa", "Cấu", "đại", "net", "mạng", "co so", "data", "khongco", "giai"};
    int lech = 0;
    for (int q = 0; q < 10; q++) {
        PrefixSearchResult kq = suggestCourses(reg, dsTV[q], 5);
        string p = normalizeSearch(dsTV[q]);

        vector<MonMau> theoMa, theoTen;
        for (size_t i = 0; i < dsMon.size(); i++) {
            if (startsWith(dsMon[i].normId, p)) {
                theoMa.push_back(dsMon[i]);
            } else if (!dsMon[i].normName.empty() && startsWith(dsMon[i].normName, p)) {
                theoTen.push_back(dsMon[i]);
            }
        }
        sort(theoMa.begin(), theoMa.end(), xepTheoMa);
        sort(theoTen.begin(), theoTen.end(), xepTheoTen);

        if (kq.total_matches != (int)(theoMa.size() + theoTen.size())) lech++;
    }
    CHECK_EQ(lech, 0);
}

void testUppercaseAccentedAndLimitOne() {
    Registry reg;
    setConfig(reg, 0, 2, 1);
    addCourse(reg, makeCourse("DASA01", "Cấu trúc dữ liệu", 3, "FIT"));
    addCourse(reg, makeCourse("DASA02", "Cấu trúc rời rạc", 3, "FIT"));
    addCourse(reg, makeCourse("DASA03", "Cầu đường đại cương", 2, "CIV"));

    PrefixSearchResult hoa = suggestCourses(reg, "CẤU TRÚC", 10);
    PrefixSearchResult thuong = suggestCourses(reg, "cau truc", 10);
    CHECK_EQ(hoa.total_matches, 2);
    CHECK_EQ(hoa.total_matches, thuong.total_matches);
    CHECK_EQ(hoa.items[0].course_id, thuong.items[0].course_id);

    PrefixSearchResult lay1 = suggestCourses(reg, "cau", 1);
    CHECK_EQ(lay1.total_matches, 3);
    CHECK_EQ(lay1.returned_count, 1);
    CHECK_EQ(lay1.remaining, 2);

    addCourse(reg, makeCourse("ARIN01", "Trí tuệ nhân tạo", 3, "FIT"));
    CHECK_EQ(suggestCourses(reg, "tri tue", 10).total_matches, 1);

    addStudent(reg, makeStudent("SV1", "An", 20));
    addClass(reg, makeClass("ARIN01_01", "ARIN01", "GV", 2, 420, 570, "A1", 0));
    registerClass(reg, "SV1", "ARIN01_01", "T1");
    Schedule caMoi;
    caMoi.day = 4;
    caMoi.start_minute = 420;
    caMoi.end_minute = 570;
    CHECK_EQ(openExtraClass(reg, "ARIN01", "ARIN01_02", "GV2", caMoi, "A2", 35).status, string("CLASS_CREATED"));
    CHECK_EQ(suggestCourses(reg, "arin", 10).items[0].open_class_count, 2);
}

int main() {
    cout << "[1] 134 chu cai tieng Viet co dau (NFC va NFD)\n";
    testEveryVietnameseLetterNFCAndNFD();
    cout << "[2] Khoang trang, U+00A0, BOM va chuoi UTF-8 bi cat\n";
    testNormalizeWhitespaceAndBrokenInput();
    cout << "[3] PrefixTrie chen, dem tien to, thu tu va loai tru\n";
    testPrefixTrieInvariants();
    cout << "[4] Doi chieu countPrefix voi dem tuan tu\n";
    testTrieRandomCountAgainstScan();
    cout << "[5] Bien do dai tien to 50/51 va gioi han K (EC33, EC34)\n";
    testEC33Boundaries();
    cout << "[6] Uu tien khop ma truoc khop ten, khong dem trung (EC35)\n";
    testEC35GroupAFillsLimit();
    cout << "[7] Doi chieu suggestCourses voi mang thu cong\n";
    testYCDX4DifferentialRandom();
    cout << "[8] Chu hoa co dau, K=1 va cap nhat khi them mon/mo lop\n";
    testUppercaseAccentedAndLimitOne();
    return finishSuite("test_d5_an");
}
