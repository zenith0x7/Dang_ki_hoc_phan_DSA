#ifndef CORE_TEXT_NORMALIZER_H
#define CORE_TEXT_NORMALIZER_H

#include <string>

namespace core {

struct KeyNormResult {
    bool valid = false;
    bool is_empty = false;
    std::string normalized;
};

std::string trimWhitespace(const std::string& input);

// CH-ID normalization for student_id, course_id, class_id, department_code:
// - Trims leading/trailing ASCII whitespace.
// - Rejects empty/whitespace-only (is_empty = true -> INVALID_INPUT).
// - Rejects internal whitespace (is_empty = false, valid = false -> NOT_FOUND / EC03).
// - Converts ASCII a-z to A-Z without stripping accents.
KeyNormResult normalizeKey(const std::string& raw);

// 4-step Vietnamese search normalization (YCĐX4, GĐ7):
// 0. Handles UTF-8 NFC and NFD combining marks (U+0300..U+036F).
// 1. Trims leading/trailing whitespace.
// 2. Collapses consecutive internal whitespace to a single space.
// 3. Lowercases ASCII and Vietnamese uppercase accented characters.
// 4. Strips Vietnamese diacritics (including Đ/đ -> d), keeping special symbols verbatim.
std::string normalizeSearch(const std::string& raw);

bool startsWith(const std::string& text, const std::string& prefix) noexcept;

}  // namespace core

#endif  // CORE_TEXT_NORMALIZER_H
