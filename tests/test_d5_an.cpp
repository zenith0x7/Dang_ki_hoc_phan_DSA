// D5 - An: chuan hoa tieng Viet, PrefixTrie, YCDX4 (bo sung cho test_yc4.cpp)
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "core/Registry.h"
#include "core/TextNormalizer.h"
#include "dsa/Trie.h"
#include "test_common.h"

using namespace core;
using namespace testutil;

// Bang 134 ky tu tieng Viet co dau: dang NFC, dang NFD (sinh bang unicodedata cua Python),
// va chu cai khong dau mong doi. Moi ky tu phai cho cung ket qua o ca hai dang.
struct VietCase {
    const char* nfc;
    const char* nfd;
    char expected;
};

static const VietCase kVietCases[] = {
    {"\xC3\xA0", "a\xCC\x80", 'a'},
    {"\xC3\xA1", "a\xCC\x81", 'a'},
    {"\xE1\xBA\xA3", "a\xCC\x89", 'a'},
    {"\xC3\xA3", "a\xCC\x83", 'a'},
    {"\xE1\xBA\xA1", "a\xCC\xA3", 'a'},
    {"\xC4\x83", "a\xCC\x86", 'a'},
    {"\xE1\xBA\xB1", "a\xCC\x86\xCC\x80", 'a'},
    {"\xE1\xBA\xAF", "a\xCC\x86\xCC\x81", 'a'},
    {"\xE1\xBA\xB3", "a\xCC\x86\xCC\x89", 'a'},
    {"\xE1\xBA\xB5", "a\xCC\x86\xCC\x83", 'a'},
    {"\xE1\xBA\xB7", "a\xCC\xA3\xCC\x86", 'a'},
    {"\xC3\xA2", "a\xCC\x82", 'a'},
    {"\xE1\xBA\xA7", "a\xCC\x82\xCC\x80", 'a'},
    {"\xE1\xBA\xA5", "a\xCC\x82\xCC\x81", 'a'},
    {"\xE1\xBA\xA9", "a\xCC\x82\xCC\x89", 'a'},
    {"\xE1\xBA\xAB", "a\xCC\x82\xCC\x83", 'a'},
    {"\xE1\xBA\xAD", "a\xCC\xA3\xCC\x82", 'a'},
    {"\xC3\x80", "A\xCC\x80", 'a'},
    {"\xC3\x81", "A\xCC\x81", 'a'},
    {"\xE1\xBA\xA2", "A\xCC\x89", 'a'},
    {"\xC3\x83", "A\xCC\x83", 'a'},
    {"\xE1\xBA\xA0", "A\xCC\xA3", 'a'},
    {"\xC4\x82", "A\xCC\x86", 'a'},
    {"\xE1\xBA\xB0", "A\xCC\x86\xCC\x80", 'a'},
    {"\xE1\xBA\xAE", "A\xCC\x86\xCC\x81", 'a'},
    {"\xE1\xBA\xB2", "A\xCC\x86\xCC\x89", 'a'},
    {"\xE1\xBA\xB4", "A\xCC\x86\xCC\x83", 'a'},
    {"\xE1\xBA\xB6", "A\xCC\xA3\xCC\x86", 'a'},
    {"\xC3\x82", "A\xCC\x82", 'a'},
    {"\xE1\xBA\xA6", "A\xCC\x82\xCC\x80", 'a'},
    {"\xE1\xBA\xA4", "A\xCC\x82\xCC\x81", 'a'},
    {"\xE1\xBA\xA8", "A\xCC\x82\xCC\x89", 'a'},
    {"\xE1\xBA\xAA", "A\xCC\x82\xCC\x83", 'a'},
    {"\xE1\xBA\xAC", "A\xCC\xA3\xCC\x82", 'a'},
    {"\xC4\x91", "\xC4\x91", 'd'},
    {"\xC4\x90", "\xC4\x90", 'd'},
    {"\xC3\xA8", "e\xCC\x80", 'e'},
    {"\xC3\xA9", "e\xCC\x81", 'e'},
    {"\xE1\xBA\xBB", "e\xCC\x89", 'e'},
    {"\xE1\xBA\xBD", "e\xCC\x83", 'e'},
    {"\xE1\xBA\xB9", "e\xCC\xA3", 'e'},
    {"\xC3\xAA", "e\xCC\x82", 'e'},
    {"\xE1\xBB\x81", "e\xCC\x82\xCC\x80", 'e'},
    {"\xE1\xBA\xBF", "e\xCC\x82\xCC\x81", 'e'},
    {"\xE1\xBB\x83", "e\xCC\x82\xCC\x89", 'e'},
    {"\xE1\xBB\x85", "e\xCC\x82\xCC\x83", 'e'},
    {"\xE1\xBB\x87", "e\xCC\xA3\xCC\x82", 'e'},
    {"\xC3\x88", "E\xCC\x80", 'e'},
    {"\xC3\x89", "E\xCC\x81", 'e'},
    {"\xE1\xBA\xBA", "E\xCC\x89", 'e'},
    {"\xE1\xBA\xBC", "E\xCC\x83", 'e'},
    {"\xE1\xBA\xB8", "E\xCC\xA3", 'e'},
    {"\xC3\x8A", "E\xCC\x82", 'e'},
    {"\xE1\xBB\x80", "E\xCC\x82\xCC\x80", 'e'},
    {"\xE1\xBA\xBE", "E\xCC\x82\xCC\x81", 'e'},
    {"\xE1\xBB\x82", "E\xCC\x82\xCC\x89", 'e'},
    {"\xE1\xBB\x84", "E\xCC\x82\xCC\x83", 'e'},
    {"\xE1\xBB\x86", "E\xCC\xA3\xCC\x82", 'e'},
    {"\xC3\xAC", "i\xCC\x80", 'i'},
    {"\xC3\xAD", "i\xCC\x81", 'i'},
    {"\xE1\xBB\x89", "i\xCC\x89", 'i'},
    {"\xC4\xA9", "i\xCC\x83", 'i'},
    {"\xE1\xBB\x8B", "i\xCC\xA3", 'i'},
    {"\xC3\x8C", "I\xCC\x80", 'i'},
    {"\xC3\x8D", "I\xCC\x81", 'i'},
    {"\xE1\xBB\x88", "I\xCC\x89", 'i'},
    {"\xC4\xA8", "I\xCC\x83", 'i'},
    {"\xE1\xBB\x8A", "I\xCC\xA3", 'i'},
    {"\xC3\xB2", "o\xCC\x80", 'o'},
    {"\xC3\xB3", "o\xCC\x81", 'o'},
    {"\xE1\xBB\x8F", "o\xCC\x89", 'o'},
    {"\xC3\xB5", "o\xCC\x83", 'o'},
    {"\xE1\xBB\x8D", "o\xCC\xA3", 'o'},
    {"\xC3\xB4", "o\xCC\x82", 'o'},
    {"\xE1\xBB\x93", "o\xCC\x82\xCC\x80", 'o'},
    {"\xE1\xBB\x91", "o\xCC\x82\xCC\x81", 'o'},
    {"\xE1\xBB\x95", "o\xCC\x82\xCC\x89", 'o'},
    {"\xE1\xBB\x97", "o\xCC\x82\xCC\x83", 'o'},
    {"\xE1\xBB\x99", "o\xCC\xA3\xCC\x82", 'o'},
    {"\xC6\xA1", "o\xCC\x9B", 'o'},
    {"\xE1\xBB\x9D", "o\xCC\x9B\xCC\x80", 'o'},
    {"\xE1\xBB\x9B", "o\xCC\x9B\xCC\x81", 'o'},
    {"\xE1\xBB\x9F", "o\xCC\x9B\xCC\x89", 'o'},
    {"\xE1\xBB\xA1", "o\xCC\x9B\xCC\x83", 'o'},
    {"\xE1\xBB\xA3", "o\xCC\x9B\xCC\xA3", 'o'},
    {"\xC3\x92", "O\xCC\x80", 'o'},
    {"\xC3\x93", "O\xCC\x81", 'o'},
    {"\xE1\xBB\x8E", "O\xCC\x89", 'o'},
    {"\xC3\x95", "O\xCC\x83", 'o'},
    {"\xE1\xBB\x8C", "O\xCC\xA3", 'o'},
    {"\xC3\x94", "O\xCC\x82", 'o'},
    {"\xE1\xBB\x92", "O\xCC\x82\xCC\x80", 'o'},
    {"\xE1\xBB\x90", "O\xCC\x82\xCC\x81", 'o'},
    {"\xE1\xBB\x94", "O\xCC\x82\xCC\x89", 'o'},
    {"\xE1\xBB\x96", "O\xCC\x82\xCC\x83", 'o'},
    {"\xE1\xBB\x98", "O\xCC\xA3\xCC\x82", 'o'},
    {"\xC6\xA0", "O\xCC\x9B", 'o'},
    {"\xE1\xBB\x9C", "O\xCC\x9B\xCC\x80", 'o'},
    {"\xE1\xBB\x9A", "O\xCC\x9B\xCC\x81", 'o'},
    {"\xE1\xBB\x9E", "O\xCC\x9B\xCC\x89", 'o'},
    {"\xE1\xBB\xA0", "O\xCC\x9B\xCC\x83", 'o'},
    {"\xE1\xBB\xA2", "O\xCC\x9B\xCC\xA3", 'o'},
    {"\xC3\xB9", "u\xCC\x80", 'u'},
    {"\xC3\xBA", "u\xCC\x81", 'u'},
    {"\xE1\xBB\xA7", "u\xCC\x89", 'u'},
    {"\xC5\xA9", "u\xCC\x83", 'u'},
    {"\xE1\xBB\xA5", "u\xCC\xA3", 'u'},
    {"\xC6\xB0", "u\xCC\x9B", 'u'},
    {"\xE1\xBB\xAB", "u\xCC\x9B\xCC\x80", 'u'},
    {"\xE1\xBB\xA9", "u\xCC\x9B\xCC\x81", 'u'},
    {"\xE1\xBB\xAD", "u\xCC\x9B\xCC\x89", 'u'},
    {"\xE1\xBB\xAF", "u\xCC\x9B\xCC\x83", 'u'},
    {"\xE1\xBB\xB1", "u\xCC\x9B\xCC\xA3", 'u'},
    {"\xC3\x99", "U\xCC\x80", 'u'},
    {"\xC3\x9A", "U\xCC\x81", 'u'},
    {"\xE1\xBB\xA6", "U\xCC\x89", 'u'},
    {"\xC5\xA8", "U\xCC\x83", 'u'},
    {"\xE1\xBB\xA4", "U\xCC\xA3", 'u'},
    {"\xC6\xAF", "U\xCC\x9B", 'u'},
    {"\xE1\xBB\xAA", "U\xCC\x9B\xCC\x80", 'u'},
    {"\xE1\xBB\xA8", "U\xCC\x9B\xCC\x81", 'u'},
    {"\xE1\xBB\xAC", "U\xCC\x9B\xCC\x89", 'u'},
    {"\xE1\xBB\xAE", "U\xCC\x9B\xCC\x83", 'u'},
    {"\xE1\xBB\xB0", "U\xCC\x9B\xCC\xA3", 'u'},
    {"\xE1\xBB\xB3", "y\xCC\x80", 'y'},
    {"\xC3\xBD", "y\xCC\x81", 'y'},
    {"\xE1\xBB\xB7", "y\xCC\x89", 'y'},
    {"\xE1\xBB\xB9", "y\xCC\x83", 'y'},
    {"\xE1\xBB\xB5", "y\xCC\xA3", 'y'},
    {"\xE1\xBB\xB2", "Y\xCC\x80", 'y'},
    {"\xC3\x9D", "Y\xCC\x81", 'y'},
    {"\xE1\xBB\xB6", "Y\xCC\x89", 'y'},
    {"\xE1\xBB\xB8", "Y\xCC\x83", 'y'},
    {"\xE1\xBB\xB4", "Y\xCC\xA3", 'y'},
};

static void testEveryVietnameseLetterNFCAndNFD() {
    int count = 0;
    for (const auto& vc : kVietCases) {
        CHECK_EQ(normalizeSearch(vc.nfc), std::string(1, vc.expected));
        CHECK_EQ(normalizeSearch(vc.nfd), std::string(1, vc.expected));
        ++count;
    }
    CHECK_EQ(count, 134);

    // Ca cau: NFC va NFD (dau o duoi truoc dau mu theo thu tu chuan) cho cung ket qua.
    std::string nfc = "Tr\xC3\xAD tu\xE1\xBB\x87 nh\xC3\xA2n t\xE1\xBA\xA1o";
    std::string nfd = "Tri\xCC\x81 tue\xCC\xA3\xCC\x82 nha\xCC\x82n ta\xCC\xA3o";
    CHECK_EQ(normalizeSearch(nfc), std::string("tri tue nhan tao"));
    CHECK_EQ(normalizeSearch(nfd), normalizeSearch(nfc));
}

static void testNormalizeWhitespaceAndBrokenInput() {
    // Tab, xuong dong, CRLF deu gop thanh 1 dau cach.
    CHECK_EQ(normalizeSearch("\tC\xE1\xBA\xA5u\r\n  tr\xC3\xBA"
                             "c\n"),
             std::string("cau truc"));
    // Khoang trang khong ngat (U+00A0) thuong gap khi copy tu web/Word.
    CHECK_EQ(normalizeSearch("C\xE1\xBA\xA5u\xC2\xA0tr\xC3\xBA"
                             "c"),
             std::string("cau truc"));
    CHECK_EQ(normalizeSearch("\xC2\xA0\xC2\xA0"
                             "abc\xC2\xA0"),
             std::string("abc"));
    // BOM o dau chuoi bi bo qua.
    CHECK_EQ(normalizeSearch("\xEF\xBB\xBF"
                             "Gi\xE1\xBA\xA3i t\xC3\xAD"
                             "ch"),
             std::string("giai tich"));
    // Chi toan dau to hop -> rong.
    CHECK_EQ(normalizeSearch("\xCC\x81\xCC\x80\xCC\xA3"), std::string(""));
    // UTF-8 hong (byte le, chuoi 3 byte bi cat) khong duoc lam treo hay doc qua cuoi chuoi.
    std::string broken1 = "ab\xC3";
    std::string broken2 = "x\xE1\xBA";
    std::string r1 = normalizeSearch(broken1);
    std::string r2 = normalizeSearch(broken2);
    CHECK(r1.size() <= broken1.size());
    CHECK(r2.size() <= broken2.size());
    CHECK_EQ(r1.substr(0, 2), std::string("ab"));
    // Chuan hoa hai lan cho cung ket qua (tinh luy dang) voi chuoi hop le.
    const char* samples[] = {"  \xC4\x90\xE1\xBA\xA1i  S\xE1\xBB\x91  ", "Ca\xCC\x82\xCC\x81u truc",
                             "@C++ *100%",
                             "\xC2\xA0"
                             "x\ty"};
    for (const char* s : samples) {
        std::string once = normalizeSearch(s);
        CHECK_EQ(normalizeSearch(once), once);
    }
}

static void testPrefixTrieInvariants() {
    dsa::PrefixTrie t;
    CHECK(t.insert("cau truc", "C1"));
    CHECK(t.insert("cau truc", "C0"));   // cung khoa, ma khac
    CHECK(!t.insert("cau truc", "C1"));  // trung (khoa, ma) bi tu choi
    CHECK(!t.insert("", "C9"));          // khoa rong bi tu choi
    CHECK(t.insert("cau", "C2"));
    CHECK(t.insert("co so", "C3"));
    CHECK(t.insert("dai so", "C4"));

    // subtree_count khong bi dem lap sau lan chen trung.
    CHECK_EQ(t.countPrefix(""), 5);
    CHECK_EQ(t.countPrefix("c"), 4);
    CHECK_EQ(t.countPrefix("ca"), 3);
    CHECK_EQ(t.countPrefix("cau truc"), 2);
    CHECK_EQ(t.countPrefix("cau truc x"), 0);
    CHECK_EQ(t.countPrefix("z"), 0);

    // Thu tu: khoa ngan hon truoc, cung khoa thi theo ma tang dan.
    std::vector<std::string> out;
    t.collectPrefix("c", 10, out);
    CHECK_EQ(out.size(), static_cast<std::size_t>(4));
    if (out.size() == 4) {
        CHECK_EQ(out[0], std::string("C2"));
        CHECK_EQ(out[1], std::string("C0"));
        CHECK_EQ(out[2], std::string("C1"));
        CHECK_EQ(out[3], std::string("C3"));
    }
    // Gioi han K va danh sach loai tru.
    out.clear();
    t.collectPrefix("c", 2, out);
    CHECK_EQ(out.size(), static_cast<std::size_t>(2));
    dsa::HashTable<bool> exclude(8);
    exclude.insertOrAssign("C2", true);
    exclude.insertOrAssign("C0", true);
    out.clear();
    t.collectPrefix("c", 2, out, &exclude);
    CHECK_EQ(out.size(), static_cast<std::size_t>(2));
    if (out.size() == 2) {
        CHECK_EQ(out[0], std::string("C1"));
        CHECK_EQ(out[1], std::string("C3"));
    }
    out.clear();
    t.collectAllPrefix("x", out);
    CHECK(out.empty());

    t.clear();
    CHECK_EQ(t.countPrefix(""), 0);
}

static void testEC33Boundaries() {
    Registry reg;
    setConfig(reg, 0, 2, 1);
    addCourse(reg, makeCourse("AAA01", std::string(50, 'a'), 3, "FIT"));
    CHECK_EQ(suggestCourses(reg, std::string(50, 'a'), 10).status, std::string("OK"));
    CHECK_EQ(suggestCourses(reg, std::string(51, 'a'), 10).status, std::string("INVALID_PREFIX"));
    // Tien to chi gom dau to hop -> rong sau chuan hoa.
    CHECK_EQ(suggestCourses(reg, "\xCC\x81\xCC\x80", 10).status, std::string("INVALID_PREFIX"));
    // INVALID_PREFIX duoc bao truoc INVALID_LIMIT.
    CHECK_EQ(suggestCourses(reg, " ", 99).status, std::string("INVALID_PREFIX"));
    CHECK_EQ(suggestCourses(reg, "aaa", 1).status, std::string("OK"));
    CHECK_EQ(suggestCourses(reg, "aaa", 50).status, std::string("OK"));
    CHECK_EQ(suggestCourses(reg, "aaa", -1).status, std::string("INVALID_LIMIT"));
    // EC34: truy van dang NFD cho cung ket qua voi NFC.
    addCourse(reg, makeCourse("MATH01", "\xC4\x90\xE1\xBA\xA1i s\xE1\xBB\x91", 3, "MATH"));
    auto a = suggestCourses(reg, "\xC4\x90\xE1\xBA\xA1i", 10);
    auto b = suggestCourses(reg,
                            "\xC4\x90"
                            "a\xCC\xA3i",
                            10);
    CHECK_EQ(a.total_matches, 1);
    CHECK_EQ(b.total_matches, 1);
    CHECK_EQ(a.query_normalized, b.query_normalized);
}

// EC35 khi nhom A (khop ma) da du K: khong lay nhom B nhung total_matches van dem du, khong trung.
static void testEC35GroupAFillsLimit() {
    Registry reg;
    setConfig(reg, 0, 2, 1);
    for (int i = 0; i < 12; ++i) {
        std::string id = std::string("NET") + (i < 10 ? "0" : "") + std::to_string(i);
        // 3 mon dau khop ca ma lan ten.
        std::string name =
            (i < 3) ? "Net programming " + std::to_string(i) : "Lap trinh " + std::to_string(i);
        addCourse(reg, makeCourse(id, name, 3, "FIT"));
    }
    for (int i = 0; i < 5; ++i) {
        addCourse(reg, makeCourse("WEB0" + std::to_string(i), "Network basics " + std::to_string(i),
                                  3, "FIT"));
    }
    auto r = suggestCourses(reg, "net", 10);
    CHECK_EQ(r.status, std::string("OK"));
    CHECK_EQ(r.total_matches, 17);  // 12 theo ma + 5 chi theo ten; 3 mon khop ca hai chi dem 1 lan
    CHECK_EQ(r.returned_count, 10);
    CHECK_EQ(r.remaining, 7);
    for (const auto& it : r.items) CHECK_EQ(it.match_by, std::string("ID"));

    auto r2 = suggestCourses(reg, "net", 15);
    CHECK_EQ(r2.returned_count, 15);
    CHECK_EQ(r2.remaining, 2);
    if (r2.items.size() == 15) {
        CHECK_EQ(r2.items[11].course_id, std::string("NET11"));
        CHECK_EQ(r2.items[12].match_by, std::string("NAME"));
        CHECK_EQ(r2.items[12].course_id, std::string("WEB00"));
    }
}

// Doi chieu ngau nhien voi cach lam tho (quet toan bo + sap), giong WL03 cua Waitlist.
struct RefCourse {
    std::string id;
    std::string normId;
    std::string normName;
};

static void referenceSuggest(const std::vector<RefCourse>& all, const std::string& p, int k,
                             int& total, std::vector<std::pair<std::string, std::string>>& items) {
    std::vector<const RefCourse*> a;
    std::vector<const RefCourse*> b;
    for (const auto& c : all) {
        bool byId = startsWith(c.normId, p);
        bool byName = !c.normName.empty() && startsWith(c.normName, p);
        if (byId)
            a.push_back(&c);
        else if (byName)
            b.push_back(&c);
    }
    std::sort(a.begin(), a.end(), [](const RefCourse* x, const RefCourse* y) {
        return x->normId != y->normId ? x->normId < y->normId : x->id < y->id;
    });
    std::sort(b.begin(), b.end(), [](const RefCourse* x, const RefCourse* y) {
        return x->normName != y->normName ? x->normName < y->normName : x->id < y->id;
    });
    total = static_cast<int>(a.size() + b.size());
    items.clear();
    for (const auto* c : a) {
        if (static_cast<int>(items.size()) >= k) break;
        items.push_back({c->id, "ID"});
    }
    for (const auto* c : b) {
        if (static_cast<int>(items.size()) >= k) break;
        items.push_back({c->id, "NAME"});
    }
}

static void testYCDX4DifferentialRandom() {
    static const char* kWords[] = {"C\xE1\xBA\xA5u",
                                   "tr\xC3\xBA"
                                   "c",
                                   "d\xE1\xBB\xAF",
                                   "li\xE1\xBB\x87u",
                                   "\xC4\x90\xE1\xBA\xA1i",
                                   "s\xE1\xBB\x91",
                                   "Gi\xE1\xBA\xA3i",
                                   "t\xC3\xAD"
                                   "ch",
                                   "M\xE1\xBA\xA1ng",
                                   "m\xC3\xA1y",
                                   "t\xC3\xADnh",
                                   "Ca\xCC\x82\xCC\x81u",
                                   "data",
                                   "net",
                                   "AI"};
    static const char* kIdHeads[] = {"DASA", "DATA", "NET", "NETW", "MATH", "AI", "CAU"};
    const int nWords = 15;
    const int nHeads = 7;

    int mismatches = 0;
    int queries = 0;
    for (unsigned seed : {1u, 7u, 2026u}) {
        std::mt19937 rng(seed);
        Registry reg;
        setConfig(reg, 0, 2, 1);
        std::vector<RefCourse> ref;
        for (int i = 0; i < 1500; ++i) {
            std::string id = std::string(kIdHeads[rng() % nHeads]) + std::to_string(rng() % 100000);
            std::string name;
            int words = static_cast<int>(rng() % 4);  // 0 tu = ten rong
            for (int w = 0; w < words; ++w) {
                if (w) name += (rng() % 5 == 0) ? "  " : " ";
                name += kWords[rng() % nWords];
            }
            if (!addCourse(reg, makeCourse(id, name, 3, "FIT"))) continue;  // trung ma thi bo
            const Course& c = reg.courses.back();
            ref.push_back({c.course_id, c.norm_id, c.norm_name});
        }

        for (int q = 0; q < 400; ++q) {
            const RefCourse& src = ref[rng() % ref.size()];
            const std::string& base =
                (rng() % 2 == 0 || src.normName.empty()) ? src.normId : src.normName;
            std::string prefix = base.substr(0, 1 + rng() % 10);
            if (rng() % 10 == 0) prefix += "zq";  // thinh thoang tao tien to khong khop
            int k = 1 + static_cast<int>(rng() % 20);

            auto got = suggestCourses(reg, prefix, k);
            std::string p = normalizeSearch(prefix);
            int total = 0;
            std::vector<std::pair<std::string, std::string>> want;
            referenceSuggest(ref, p, k, total, want);
            ++queries;

            bool same = got.total_matches == total &&
                        got.status == std::string(total == 0 ? "NO_MATCH" : "OK") &&
                        got.items.size() == want.size() &&
                        got.remaining == total - static_cast<int>(want.size());
            for (std::size_t i = 0; same && i < want.size(); ++i) {
                same = got.items[i].course_id == want[i].first &&
                       got.items[i].match_by == want[i].second;
            }
            if (!same) {
                if (mismatches < 3) {
                    std::cerr << "[YC4-DIFF] seed=" << seed << " prefix='" << p << "' k=" << k
                              << " got_total=" << got.total_matches << " want_total=" << total
                              << "\n";
                }
                ++mismatches;
            }
        }
    }
    CHECK_EQ(queries, 1200);
    CHECK_EQ(mismatches, 0);
}

static void testTrieRandomCountAgainstScan() {
    dsa::PrefixTrie r;
    std::vector<std::string> keys;
    std::mt19937 rng(25110130);
    for (int i = 0; i < 500; ++i) {
        std::string k;
        for (int len = 1 + static_cast<int>(rng() % 6); len > 0; --len) {
            k += static_cast<char>('a' + rng() % 3);
        }
        keys.push_back(k);
        r.insert(k, std::to_string(i));
    }
    int bad = 0;
    for (const std::string p : {"a", "b", "ab", "abc", "cccc", "z"}) {
        int n = 0;
        for (const auto& k : keys) n += startsWith(k, p) ? 1 : 0;
        std::vector<std::string> got;
        r.collectAllPrefix(p, got);
        if (r.countPrefix(p) != n || static_cast<int>(got.size()) != n) ++bad;
    }
    CHECK_EQ(bad, 0);
}

int main() {
    testEveryVietnameseLetterNFCAndNFD();
    testNormalizeWhitespaceAndBrokenInput();
    testPrefixTrieInvariants();
    testTrieRandomCountAgainstScan();
    testEC33Boundaries();
    testEC35GroupAFillsLimit();
    testYCDX4DifferentialRandom();
    return finishSuite("test_d5_an");
}
