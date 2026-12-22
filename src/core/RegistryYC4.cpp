#include "core/Registry.h"

#include "core/TextNormalizer.h"

namespace core {

// YCĐX4: Prefix autocomplete on course_id (Group A) and course_name (Group B) using
// two sparse PrefixTries with subtree_count and 4-step Vietnamese normalization.
// Output 8 error order: INVALID_PREFIX -> INVALID_LIMIT.
PrefixSearchResult suggestCourses(const Registry& reg, const std::string& prefixRaw, int kLimit) {
    PrefixSearchResult res;
    std::string norm = normalizeSearch(prefixRaw);
    res.query_normalized = norm;

    if (norm.empty() || norm.size() > 50) {
        res.status = "INVALID_PREFIX";
        res.message = "Tien to sau chuan hoa phai co do dai tu 1 den 50 ky tu";
        return res;
    }
    if (kLimit < 1 || kLimit > 50) {
        res.status = "INVALID_LIMIT";
        res.message = "Gioi han ket qua K_limit phai nam trong doan 1..50";
        return res;
    }

    int cntId = reg.idTrie.countPrefix(norm);
    int cntName = reg.nameTrie.countPrefix(norm);

    if (cntId == 0 && cntName == 0) {
        res.status = "NO_MATCH";
        res.message = "Khong co hoc phan nao khop tien to";
        return res;
    }

    // Group A: matches by course_id (ascending normalized ASCII).
    std::vector<std::string> groupAIds;
    groupAIds.reserve(static_cast<std::size_t>(kLimit));
    if (cntId > 0) {
        reg.idTrie.collectPrefix(norm, kLimit, groupAIds);
    }

    // Track Group A IDs so Group B never duplicates a course already matched by ID.
    dsa::HashTable<bool> seenIds(static_cast<std::size_t>(groupAIds.size() * 2 + 16));
    for (const auto& cid : groupAIds) {
        seenIds.insertOrAssign(cid, true);
    }

    // Group B: matches ONLY by course_name (only queried if Group A < kLimit, which implies
    // groupAIds already contains 100% of all ID-matching courses).
    std::vector<std::string> groupBIds;
    int needB = kLimit - static_cast<int>(groupAIds.size());
    if (needB > 0 && cntName > 0) {
        groupBIds.reserve(static_cast<std::size_t>(needB));
        reg.nameTrie.collectPrefix(norm, needB, groupBIds, &seenIds);
    }

    // Exact total_matches without double-counting courses matching both ID and NAME (EC35).
    int overlap = 0;
    if (cntId > 0 && cntName > 0) {
        if (cntId <= cntName) {
            std::vector<std::string> allIdMatches;
            allIdMatches.reserve(static_cast<std::size_t>(cntId));
            reg.idTrie.collectAllPrefix(norm, allIdMatches);
            for (const auto& cid : allIdMatches) {
                const int* cIdxPtr = reg.courseIndex.find(cid);
                if (!cIdxPtr) continue;
                const Course& crs = reg.courses[*cIdxPtr];
                if (!crs.norm_name.empty() && startsWith(crs.norm_name, norm)) {
                    ++overlap;
                }
            }
        } else {
            std::vector<std::string> allNameMatches;
            allNameMatches.reserve(static_cast<std::size_t>(cntName));
            reg.nameTrie.collectAllPrefix(norm, allNameMatches);
            for (const auto& cid : allNameMatches) {
                const int* cIdxPtr = reg.courseIndex.find(cid);
                if (!cIdxPtr) continue;
                const Course& crs = reg.courses[*cIdxPtr];
                if (startsWith(crs.norm_id, norm)) {
                    ++overlap;
                }
            }
        }
    }

    auto appendItem = [&](const std::string& cid, const std::string& matchBy) {
        const int* cIdxPtr = reg.courseIndex.find(cid);
        if (!cIdxPtr) return;
        const Course& crs = reg.courses[*cIdxPtr];
        CourseSuggestionItem item;
        item.course_id = crs.course_id;
        item.course_name = crs.course_name;
        item.credits = crs.credits;
        item.department_code = crs.department_code;
        item.open_class_count = crs.open_class_count;
        item.match_by = matchBy;
        res.items.push_back(std::move(item));
    };

    res.items.reserve(groupAIds.size() + groupBIds.size());
    for (const auto& cid : groupAIds) {
        appendItem(cid, "ID");
    }
    for (const auto& cid : groupBIds) {
        appendItem(cid, "NAME");
    }

    res.status = "OK";
    res.total_matches = cntId + cntName - overlap;
    res.returned_count = static_cast<int>(res.items.size());
    res.remaining = res.total_matches - res.returned_count;
    return res;
}

}  // namespace core
