#include "core/TextNormalizer.h"

#include <cstring>

namespace core {

namespace {

bool isSpace(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}

// Bang anh xa ky tu tieng Viet co dau (UTF-8 NFC) ve chu thuong khong dau.
struct VietRule {
    const char* utf8;
    char ascii;
};

const VietRule kVietMap[] = {
    // a / A
    {"à", 'a'}, {"á", 'a'}, {"ả", 'a'}, {"ã", 'a'}, {"ạ", 'a'}, {"ă", 'a'}, {"ằ", 'a'},
    {"ắ", 'a'}, {"ẳ", 'a'}, {"ẵ", 'a'}, {"ặ", 'a'}, {"â", 'a'}, {"ầ", 'a'}, {"ấ", 'a'},
    {"ẩ", 'a'}, {"ẫ", 'a'}, {"ậ", 'a'}, {"À", 'a'}, {"Á", 'a'}, {"Ả", 'a'}, {"Ã", 'a'},
    {"Ạ", 'a'}, {"Ă", 'a'}, {"Ằ", 'a'}, {"Ắ", 'a'}, {"Ẳ", 'a'}, {"Ẵ", 'a'}, {"Ặ", 'a'},
    {"Â", 'a'}, {"Ầ", 'a'}, {"Ấ", 'a'}, {"Ẩ", 'a'}, {"Ẫ", 'a'}, {"Ậ", 'a'},
    // d / D
    {"đ", 'd'}, {"Đ", 'd'},
    // e / E
    {"è", 'e'}, {"é", 'e'}, {"ẻ", 'e'}, {"ẽ", 'e'}, {"ẹ", 'e'}, {"ê", 'e'}, {"ề", 'e'},
    {"ế", 'e'}, {"ể", 'e'}, {"ễ", 'e'}, {"ệ", 'e'}, {"È", 'e'}, {"É", 'e'}, {"Ẻ", 'e'},
    {"Ẽ", 'e'}, {"Ẹ", 'e'}, {"Ê", 'e'}, {"Ề", 'e'}, {"Ế", 'e'}, {"Ể", 'e'}, {"Ễ", 'e'},
    {"Ệ", 'e'},
    // i / I
    {"ì", 'i'}, {"í", 'i'}, {"ỉ", 'i'}, {"ĩ", 'i'}, {"ị", 'i'}, {"Ì", 'i'}, {"Í", 'i'},
    {"Ỉ", 'i'}, {"Ĩ", 'i'}, {"Ị", 'i'},
    // o / O
    {"ò", 'o'}, {"ó", 'o'}, {"ỏ", 'o'}, {"õ", 'o'}, {"ọ", 'o'}, {"ô", 'o'}, {"ồ", 'o'},
    {"ố", 'o'}, {"ổ", 'o'}, {"ỗ", 'o'}, {"ộ", 'o'}, {"ơ", 'o'}, {"ờ", 'o'}, {"ớ", 'o'},
    {"ở", 'o'}, {"ỡ", 'o'}, {"ợ", 'o'}, {"Ò", 'o'}, {"Ó", 'o'}, {"Ỏ", 'o'}, {"Õ", 'o'},
    {"Ọ", 'o'}, {"Ô", 'o'}, {"Ồ", 'o'}, {"Ố", 'o'}, {"Ổ", 'o'}, {"Ỗ", 'o'}, {"Ộ", 'o'},
    {"Ơ", 'o'}, {"Ờ", 'o'}, {"Ớ", 'o'}, {"Ở", 'o'}, {"Ỡ", 'o'}, {"Ợ", 'o'},
    // u / U
    {"ù", 'u'}, {"ú", 'u'}, {"ủ", 'u'}, {"ũ", 'u'}, {"ụ", 'u'}, {"ư", 'u'}, {"ừ", 'u'},
    {"ứ", 'u'}, {"ử", 'u'}, {"ữ", 'u'}, {"ự", 'u'}, {"Ù", 'u'}, {"Ú", 'u'}, {"Ủ", 'u'},
    {"Ũ", 'u'}, {"Ụ", 'u'}, {"Ư", 'u'}, {"Ừ", 'u'}, {"Ứ", 'u'}, {"Ử", 'u'}, {"Ữ", 'u'},
    {"Ự", 'u'},
    // y / Y
    {"ỳ", 'y'}, {"ý", 'y'}, {"ỷ", 'y'}, {"ỹ", 'y'}, {"ỵ", 'y'}, {"Ỳ", 'y'}, {"Ý", 'y'},
    {"Ỷ", 'y'}, {"Ỹ", 'y'}, {"Ỵ", 'y'},
};

}  // namespace

std::string trimWhitespace(const std::string& s) {
    std::size_t l = 0, r = s.size();
    while (l < r && isSpace(static_cast<unsigned char>(s[l]))) ++l;
    while (r > l && isSpace(static_cast<unsigned char>(s[r - 1]))) --r;
    return s.substr(l, r - l);
}

// CH-ID: cat khoang trang 2 dau, cam khoang trang o giua, doi in hoa ASCII.
KeyNormResult normalizeKey(const std::string& raw) {
    std::string trimmed = trimWhitespace(raw);
    if (trimmed.empty()) return {false, true, ""};

    std::string out;
    out.reserve(trimmed.size());
    for (unsigned char c : trimmed) {
        if (isSpace(c)) return {false, false, ""};
        out.push_back((c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A')
                                             : static_cast<char>(c));
    }
    return {true, false, out};
}

// Chuan hoa 4 buoc cho YCDX4 (ho tro ca Unicode NFC va dau to hop NFD).
std::string normalizeSearch(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    bool needSpace = false;

    for (std::size_t i = 0; i < raw.size();) {
        unsigned char b0 = static_cast<unsigned char>(raw[i]);

        // Bo qua UTF-8 BOM neu co o dau tep.
        if (i + 2 < raw.size() && b0 == 0xEF && static_cast<unsigned char>(raw[i + 1]) == 0xBB &&
            static_cast<unsigned char>(raw[i + 2]) == 0xBF) {
            i += 3;
            continue;
        }
        // Bo qua dau ket hop NFD (U+0300..U+036F trong UTF-8 la 0xCC 80..BF hoac 0xCD 80..AF).
        if (i + 1 < raw.size()) {
            unsigned char b1 = static_cast<unsigned char>(raw[i + 1]);
            if ((b0 == 0xCC && b1 >= 0x80 && b1 <= 0xBF) ||
                (b0 == 0xCD && b1 >= 0x80 && b1 <= 0xAF)) {
                i += 2;
                continue;
            }
        }
        // Gop nhieu khoang trang thanh 1 dau cach (bo khoang trang dau/cuoi).
        // Tinh ca khoang trang khong ngat U+00A0 (0xC2 0xA0) hay gap khi copy tu web/Word.
        bool nbsp = b0 == 0xC2 && i + 1 < raw.size() && static_cast<unsigned char>(raw[i + 1]) == 0xA0;
        if (isSpace(b0) || nbsp) {
            if (!out.empty()) needSpace = true;
            i += nbsp ? 2 : 1;
            continue;
        }

        if (needSpace) {
            out.push_back(' ');
            needSpace = false;
        }

        // Ky tu ASCII thuong: ha chu thuong.
        if (b0 < 0x80) {
            out.push_back((b0 >= 'A' && b0 <= 'Z') ? static_cast<char>(b0 - 'A' + 'a')
                                                   : static_cast<char>(b0));
            ++i;
            continue;
        }

        // Thu doi ky tu tieng Viet co dau theo bang kVietMap.
        bool matched = false;
        for (const auto& rule : kVietMap) {
            std::size_t len = std::strlen(rule.utf8);
            if (i + len <= raw.size() && raw.compare(i, len, rule.utf8) == 0) {
                out.push_back(rule.ascii);
                i += len;
                matched = true;
                break;
            }
        }
        if (!matched) {
            out.push_back(static_cast<char>(b0));
            ++i;
        }
    }
    return out;
}

bool startsWith(const std::string& text, const std::string& prefix) noexcept {
    return prefix.size() <= text.size() && text.compare(0, prefix.size(), prefix) == 0;
}

}  // namespace core
