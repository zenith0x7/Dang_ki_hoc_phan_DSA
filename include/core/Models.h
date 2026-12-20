#ifndef CORE_MODELS_H
#define CORE_MODELS_H

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "dsa/Waitlist.h"

namespace core {

struct Schedule {
    int day = 0;           // 2 = Monday .. 8 = Sunday
    int start_minute = 0;  // [0, 1440)
    int end_minute = 0;    // (start_minute, 1440]

    bool isValid() const noexcept {
        return day >= 2 && day <= 8 && start_minute >= 0 && end_minute <= 1440 &&
               start_minute < end_minute;
    }

    // RB4 & EC08: half-open [start, end) overlap; end_1 == start_2 does NOT overlap.
    bool overlaps(const Schedule& other) const noexcept {
        if (day != other.day) return false;
        return start_minute < other.end_minute && other.start_minute < end_minute;
    }

    std::string format() const {
        auto fmtMin = [](int m) {
            std::ostringstream oss;
            oss << std::setw(2) << std::setfill('0') << (m / 60) << ":"
                << std::setw(2) << std::setfill('0') << (m % 60);
            return oss.str();
        };
        std::ostringstream oss;
        if (day == 8) {
            oss << "CN ";
        } else {
            oss << "T" << day << " ";
        }
        oss << fmtMin(start_minute) << "-" << fmtMin(end_minute);
        return oss.str();
    }
};

struct Enrollment {
    std::string student_id;
    std::string class_id;
    std::string course_id;
    std::string enrolled_at;
    bool is_special = false;
    std::string special_reason;
    // Cached immutable class fields for cache-friendly O(d) conflict & credit checks.
    Schedule schedule;
    int credits = 0;
};

struct Student {
    std::string student_id;
    std::string full_name;
    std::string email;
    std::string major_code;
    std::string cohort;
    int max_credits = 0;
    int current_credits = 0;
    std::vector<Enrollment> enrollments;
    std::vector<std::string> waitlisted_class_ids;
};

struct Course {
    std::string course_id;
    std::string course_name;
    int credits = 0;
    std::string department_code;
    // Derived counters (recomputed on load per EC32, maintained on mutations).
    int open_class_count = 0;
    int total_waitlist = 0;
    // Indices into Registry::classes (never raw pointers).
    std::vector<int> classes;
    // Cached 4-step normalized forms for YCĐX4.
    std::string norm_id;
    std::string norm_name;
};

struct ClassSection {
    std::string class_id;
    std::string course_id;
    std::string lecturer;
    Schedule schedule;
    std::string room;
    int max_capacity = 0;
    int enrolled_count = 0;
    int special_count = 0;
    int waitlist_count = 0;
    bool is_added = false;
    dsa::Waitlist waitlist;

    // Signed subtraction clamped to >= 0 (never underflows when enrolled_count > max_capacity).
    int availableSlots() const noexcept {
        int diff = max_capacity - enrolled_count;
        return diff > 0 ? diff : 0;
    }
};

// ---------------- Read / Query Views ----------------

struct ClassView {
    std::string class_id;
    std::string course_id;
    std::string course_name;
    int credits = 0;
    std::string department_code;
    std::string lecturer;
    Schedule schedule;
    std::string room;
    int max_capacity = 0;
    int enrolled_count = 0;
    int special_count = 0;
    bool is_added = false;
    int available_slots = 0;
    int waitlist_count = 0;
};

struct StudentEnrolledView {
    std::string class_id;
    std::string course_id;
    std::string course_name;
    int credits = 0;
    Schedule schedule;
    bool is_special = false;
    std::string special_reason;
};

struct StudentWaitlistedView {
    std::string class_id;
    std::string course_id;
    std::string course_name;
    int64_t seq_no = 0;
    std::string timestamp;
};

struct StudentView {
    std::string student_id;
    std::string full_name;
    std::string email;
    std::string major_code;
    std::string cohort;
    int current_credits = 0;
    int max_credits = 0;
    std::vector<StudentEnrolledView> enrolled;
    std::vector<StudentWaitlistedView> waitlisted;
};

struct LookupClassResult {
    std::string status;  // FOUND, NOT_FOUND, INVALID_INPUT
    ClassView data;
    std::string message;
};

struct LookupStudentResult {
    std::string status;  // FOUND, NOT_FOUND, INVALID_INPUT
    StudentView data;
    std::string message;
};

struct FilterResult {
    std::string status;  // OK, INVALID_PARAMETER, INVALID_INPUT
    std::vector<ClassView> items;
    std::string message;
};

struct SuggestAlternativesResult {
    std::string status;  // OK, INVALID_INPUT, STUDENT_NOT_FOUND, COURSE_NOT_FOUND, CLASS_NOT_FOUND
    std::vector<ClassView> items;
    std::string message;
};

// ---------------- Mutation / Decision Results ----------------

struct PromotedCandidate {
    std::string student_id;
    int64_t seq_no = 0;
};

struct EvictedCandidate {
    std::string student_id;
    int64_t seq_no = 0;
    std::string reason;             // TIME_CONFLICT, CREDIT_LIMIT, DUPLICATE_COURSE
    std::string conflict_class_id;  // populated when reason == TIME_CONFLICT
};

struct PromotionReport {
    std::vector<PromotedCandidate> promoted;
    std::vector<EvictedCandidate> evicted;
    bool waitlist_empty = false;  // WAITLIST_EMPTY flag when waitlist drains before filling slots
};

struct OpResult {
    std::string status;
    std::string message;
    int rank = 0;
    int waitlist_total = 0;
    int64_t seq_no = 0;
    std::string timestamp;
    std::string conflict_class_id;
    std::string removed_waitlist_class_id;
    int open_class_count = 0;
    PromotionReport promotion;
    std::vector<ClassView> suggestions;
};

// ---------------- YCĐX4 Prefix Autocomplete ----------------

struct CourseSuggestionItem {
    std::string course_id;
    std::string course_name;
    int credits = 0;
    std::string department_code;
    int open_class_count = 0;
    std::string match_by;  // "ID" or "NAME"
};

struct PrefixSearchResult {
    std::string status;  // OK, NO_MATCH, INVALID_PREFIX, INVALID_LIMIT
    std::string query_normalized;
    int total_matches = 0;
    int returned_count = 0;
    int remaining = 0;
    std::vector<CourseSuggestionItem> items;
    std::string message;
};

}  // namespace core

#endif  // CORE_MODELS_H
