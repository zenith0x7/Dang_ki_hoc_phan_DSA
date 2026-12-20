#ifndef CORE_REGISTRY_H
#define CORE_REGISTRY_H

#include <cstdint>
#include <string>
#include <vector>

#include "core/Models.h"
#include "dsa/HashTable.h"
#include "dsa/Trie.h"

namespace core {

struct Registry {
    // Ground-truth entity arrays in RAM (indices are int, never raw pointers).
    std::vector<Student> students;
    std::vector<Course> courses;
    std::vector<ClassSection> classes;

    // PĐT configuration and global waitlist monotonic counter.
    int waitlist_threshold_k = 0;
    int max_extra_classes_n = 0;
    int64_t next_seq_no = 1;
    bool config_loaded = false;

    // Secondary indices pointing to ground-truth vector indices.
    dsa::HashTable<int> classIndex;    // normalized class_id -> index in classes
    dsa::HashTable<int> studentIndex;  // normalized student_id -> index in students
    dsa::HashTable<int> courseIndex;   // normalized course_id -> index in courses

    // MC2(a) static index per day (indices 2..8 used), sorted ascending by (credits, class_id).
    std::vector<int> dayIndex[9];

    // YCĐX4 prefix tries over normalized course_id and normalized course_name.
    dsa::PrefixTrie idTrie;
    dsa::PrefixTrie nameTrie;
};

// Shared two-key comparator for MC2(a) and YCĐX2:
// Primary: available_slots descending; Secondary: class_id ascending (ASCII).
struct ClassSlotComparator {
    const Registry* reg = nullptr;

    bool operator()(int lhsIdx, int rhsIdx) const noexcept {
        const ClassSection& a = reg->classes[lhsIdx];
        const ClassSection& b = reg->classes[rhsIdx];
        int slotsA = a.availableSlots();
        int slotsB = b.availableSlots();
        if (slotsA != slotsB) {
            return slotsA > slotsB;
        }
        return a.class_id < b.class_id;
    }
};

// ---------------- RegistryCore.cpp: Lifecycle, Load Builders & Low-level State ----------------

void clearRegistry(Registry& reg);
bool setConfig(Registry& reg, int k, int n, int64_t nextSeqNo);

bool addStudent(Registry& reg, const Student& student, std::string* errOut = nullptr);
bool addCourse(Registry& reg, const Course& course, std::string* errOut = nullptr);
bool addClass(Registry& reg, const ClassSection& cls, bool insertDayIdx = true,
              std::string* errOut = nullptr);

void insertIntoDayIndex(Registry& reg, int classIdx);
void rebuildDayIndices(Registry& reg);
void recomputeAllCounters(Registry& reg);

ClassView buildClassView(const Registry& reg, int classIdx);
StudentView buildStudentView(const Registry& reg, int studentIdx);

// Low-level state mutation primitives (single source of truth synchronization per D3 Sec 3.2).
void enrollLowLevel(Registry& reg, int studentIdx, int classIdx, const std::string& enrolledAt,
                    bool isSpecial, const std::string& specialReason);
bool unenrollLowLevel(Registry& reg, int studentIdx, int classIdx, Enrollment* removedOut = nullptr);
bool enqueueWaitingLowLevel(Registry& reg, int studentIdx, int classIdx, int64_t seqNo,
                            const std::string& timestamp);
bool removeWaitingLowLevel(Registry& reg, int studentIdx, int classIdx,
                           dsa::WaitListEntry* removedOut = nullptr);

// Core student & PĐT operations.
OpResult registerClass(Registry& reg, const std::string& studentIdRaw,
                       const std::string& classIdRaw, const std::string& timestamp);
OpResult dropClass(Registry& reg, const std::string& studentIdRaw, const std::string& classIdRaw,
                   const std::string& timestamp);
OpResult updateCapacity(Registry& reg, const std::string& classIdRaw, int newCapacity,
                        const std::string& timestamp);
OpResult openExtraClass(Registry& reg, const std::string& courseIdRaw,
                        const std::string& classIdRaw, const std::string& lecturerRaw,
                        const Schedule& schedule, const std::string& roomRaw, int maxCapacity);

// ---------------- RegistryRules.cpp: Reusable RB1-RB10 Validators ----------------

int findEnrollmentIndex(const Student& student, const std::string& classId) noexcept;
bool isEnrolledInCourse(const Student& student, const std::string& courseId,
                        const std::string& ignoreClassId = "") noexcept;
bool isWaitlistedInCourse(const Registry& reg, const Student& student, const std::string& courseId,
                          std::string* foundClassIdOut = nullptr) noexcept;
bool findTimeConflict(const Student& student, const Schedule& target,
                      std::string* conflictClassIdOut = nullptr,
                      const std::string& ignoreClassId = "") noexcept;
bool exceedsCreditLimit(const Student& student, int addCredits) noexcept;
int countAddedClassesForCourse(const Registry& reg, const Course& course) noexcept;
bool canAcceptEnrollmentOnLoad(const ClassSection& cls, bool isSpecial) noexcept;

// ---------------- MC1 (RegistryMC1.cpp) ----------------

LookupClassResult findClass(const Registry& reg, const std::string& classIdRaw);
LookupStudentResult findStudent(const Registry& reg, const std::string& studentIdRaw);

// ---------------- MC2(a) (RegistryMC2a.cpp) ----------------

FilterResult filterClasses(const Registry& reg, int creditMin, int creditMax, int day,
                           const std::string& departmentCodeRaw = "");

// ---------------- MC2(b) & YCĐX3 (RegistryWaitlist.cpp) ----------------

PromotionReport fillVacancies(Registry& reg, int classIdx, const std::string& timestamp);
OpResult waitlistRank(const Registry& reg, const std::string& studentIdRaw,
                      const std::string& classIdRaw);
OpResult withdrawWaitlist(Registry& reg, const std::string& studentIdRaw,
                          const std::string& classIdRaw);

// ---------------- YCĐX1 (RegistryYC1.cpp) ----------------

OpResult transferClass(Registry& reg, const std::string& studentIdRaw,
                       const std::string& oldClassIdRaw, const std::string& newClassIdRaw,
                       const std::string& timestamp);

// ---------------- YCĐX2 (RegistryYC2.cpp) ----------------

SuggestAlternativesResult suggestAlternatives(const Registry& reg, const std::string& studentIdRaw,
                                              const std::string& courseIdRaw,
                                              const std::string& excludeClassIdRaw = "");

// ---------------- YCĐX4 (RegistryYC4.cpp) ----------------

PrefixSearchResult suggestCourses(const Registry& reg, const std::string& prefixRaw,
                                  int kLimit = 10);

// ---------------- YCĐX5 (RegistryYC5.cpp) ----------------

OpResult specialEnroll(Registry& reg, const std::string& studentIdRaw,
                       const std::string& classIdRaw, const std::string& specialReasonRaw,
                       const std::string& timestamp);

}  // namespace core

#endif  // CORE_REGISTRY_H
