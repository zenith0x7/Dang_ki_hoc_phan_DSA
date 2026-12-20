#include "core/Registry.h"

namespace core {

int findEnrollmentIndex(const Student& student, const std::string& classId) noexcept {
    for (std::size_t i = 0; i < student.enrollments.size(); ++i) {
        if (student.enrollments[i].class_id == classId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool isEnrolledInCourse(const Student& student, const std::string& courseId,
                        const std::string& ignoreClassId) noexcept {
    for (const auto& en : student.enrollments) {
        if (!ignoreClassId.empty() && en.class_id == ignoreClassId) {
            continue;
        }
        if (en.course_id == courseId) {
            return true;
        }
    }
    return false;
}

bool isWaitlistedInCourse(const Registry& reg, const Student& student, const std::string& courseId,
                          std::string* foundClassIdOut) noexcept {
    const int* cIdxPtr = reg.courseIndex.find(courseId);
    if (!cIdxPtr) return false;
    const Course& crs = reg.courses[*cIdxPtr];
    for (int clsIdx : crs.classes) {
        const ClassSection& cls = reg.classes[clsIdx];
        if (cls.waitlist.wlContains(student.student_id)) {
            if (foundClassIdOut) {
                *foundClassIdOut = cls.class_id;
            }
            return true;
        }
    }
    return false;
}

bool findTimeConflict(const Student& student, const Schedule& target,
                      std::string* conflictClassIdOut, const std::string& ignoreClassId) noexcept {
    for (const auto& en : student.enrollments) {
        if (!ignoreClassId.empty() && en.class_id == ignoreClassId) {
            continue;
        }
        if (en.schedule.overlaps(target)) {
            if (conflictClassIdOut) {
                *conflictClassIdOut = en.class_id;
            }
            return true;
        }
    }
    return false;
}

bool exceedsCreditLimit(const Student& student, int addCredits) noexcept {
    return (student.current_credits + addCredits) > student.max_credits;
}

int countAddedClassesForCourse(const Registry& reg, const Course& course) noexcept {
    int count = 0;
    for (int clsIdx : course.classes) {
        if (reg.classes[clsIdx].is_added) {
            ++count;
        }
    }
    return count;
}

// EC29 invariant: overflow above max_capacity must never exceed special_count.
bool canAcceptEnrollmentOnLoad(const ClassSection& cls, bool isSpecial) noexcept {
    int nextEnrolled = cls.enrolled_count + 1;
    int nextSpecial = cls.special_count + (isSpecial ? 1 : 0);
    int overflow = nextEnrolled - cls.max_capacity;
    if (overflow <= 0) return true;
    return overflow <= nextSpecial;
}

}  // namespace core
