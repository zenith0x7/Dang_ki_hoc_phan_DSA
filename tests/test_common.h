#ifndef TESTS_TEST_COMMON_H
#define TESTS_TEST_COMMON_H

#include <cstdlib>
#include <iostream>
#include <string>

#include "core/Registry.h"

namespace testutil {

inline int& failCount() {
    static int fails = 0;
    return fails;
}

inline int& passCount() {
    static int passes = 0;
    return passes;
}

inline void checkImpl(bool cond, const char* expr, const char* file, int line) {
    if (cond) {
        ++passCount();
    } else {
        ++failCount();
        std::cerr << "[FAIL] " << file << ":" << line << " -> " << expr << "\n";
    }
}

template <typename A, typename B>
inline void checkEqImpl(const A& a, const B& b, const char* exprA, const char* exprB,
                        const char* file, int line) {
    if (a == b) {
        ++passCount();
    } else {
        ++failCount();
        std::cerr << "[FAIL] " << file << ":" << line << " -> " << exprA << " (" << a
                  << ") != " << exprB << " (" << b << ")\n";
    }
}

inline int finishSuite(const std::string& suiteName) {
    std::cout << "[" << suiteName << "] Passed assertions: " << passCount()
              << ", Failed: " << failCount() << "\n";
    return failCount() == 0 ? 0 : 1;
}

inline core::Student makeStudent(const std::string& id, const std::string& name, int maxCredits) {
    core::Student s;
    s.student_id = id;
    s.full_name = name;
    s.email = id + "@student.edu.vn";
    s.major_code = "CNTT";
    s.cohort = "K25";
    s.max_credits = maxCredits;
    return s;
}

inline core::Course makeCourse(const std::string& id, const std::string& name, int credits,
                               const std::string& dept) {
    core::Course c;
    c.course_id = id;
    c.course_name = name;
    c.credits = credits;
    c.department_code = dept;
    return c;
}

inline core::ClassSection makeClass(const std::string& cid, const std::string& crsId,
                                    const std::string& lecturer, int day, int startMin, int endMin,
                                    const std::string& room, int cap, bool isAdded = false) {
    core::ClassSection cls;
    cls.class_id = cid;
    cls.course_id = crsId;
    cls.lecturer = lecturer;
    cls.schedule = core::Schedule{day, startMin, endMin};
    cls.room = room;
    cls.max_capacity = cap;
    cls.is_added = isAdded;
    return cls;
}

}  // namespace testutil

#define CHECK(expr) ::testutil::checkImpl(static_cast<bool>(expr), #expr, __FILE__, __LINE__)
#define CHECK_EQ(a, b) ::testutil::checkEqImpl((a), (b), #a, #b, __FILE__, __LINE__)

#endif  // TESTS_TEST_COMMON_H
