#include "core/Registry.h"

#include "core/TextNormalizer.h"
#include "dsa/Algorithms.h"

namespace core
{

    void clearRegistry(Registry &reg)
    {
        reg.students.clear();
        reg.courses.clear();
        reg.classes.clear();
        reg.waitlist_threshold_k = 0;
        reg.max_extra_classes_n = 0;
        reg.next_seq_no = 1;
        reg.config_loaded = false;
        reg.classIndex.clear();
        reg.studentIndex.clear();
        reg.courseIndex.clear();
        for (int d = 0; d < 9; ++d)
            reg.dayIndex[d].clear();
        reg.idTrie.clear();
        reg.nameTrie.clear();
    }

    bool setConfig(Registry &reg, int k, int n, int64_t nextSeqNo)
    {
        if (k < 0 || n < 0)
            return false;
        reg.waitlist_threshold_k = k;
        reg.max_extra_classes_n = n;
        reg.next_seq_no = (nextSeqNo >= 1) ? nextSeqNo : 1;
        reg.config_loaded = true;
        return true;
    }

    bool addStudent(Registry &reg, const Student &student, std::string *errOut)
    {
        KeyNormResult id = normalizeKey(student.student_id);
        if (!id.valid)
        {
            if (errOut)
                *errOut = "student_id khong hop le";
            return false;
        }
        if (student.max_credits <= 0)
        {
            if (errOut)
                *errOut = "max_credits phai > 0";
            return false;
        }
        if (reg.studentIndex.contains(id.normalized))
        {
            if (errOut)
                *errOut = "Trung student_id: " + id.normalized;
            return false;
        }

        Student s = student;
        s.student_id = id.normalized;
        s.full_name = trimWhitespace(s.full_name);
        s.email = trimWhitespace(s.email);
        s.major_code = trimWhitespace(s.major_code);
        s.cohort = trimWhitespace(s.cohort);
        s.current_credits = 0;
        s.enrollments.clear();
        s.waitlisted_class_ids.clear();

        int idx = static_cast<int>(reg.students.size());
        reg.students.push_back(s);
        reg.studentIndex.insertOrAssign(s.student_id, idx);
        return true;
    }

    bool addCourse(Registry &reg, const Course &course, std::string *errOut)
    {
        KeyNormResult id = normalizeKey(course.course_id);
        KeyNormResult dept = normalizeKey(course.department_code);
        if (!id.valid || !dept.valid || course.credits < 1)
        {
            if (errOut)
                *errOut = "Du lieu hoc phan khong hop le";
            return false;
        }
        if (reg.courseIndex.contains(id.normalized))
        {
            if (errOut)
                *errOut = "Trung course_id: " + id.normalized;
            return false;
        }

        Course c = course;
        c.course_id = id.normalized;
        c.course_name = trimWhitespace(c.course_name); // Duoc phep rong theo EC03
        c.department_code = dept.normalized;
        c.open_class_count = 0;
        c.total_waitlist = 0;
        c.classes.clear();
        c.norm_id = normalizeSearch(c.course_id);
        c.norm_name = normalizeSearch(c.course_name);

        int idx = static_cast<int>(reg.courses.size());
        reg.courses.push_back(c);
        reg.courseIndex.insertOrAssign(c.course_id, idx);
        reg.idTrie.insert(c.norm_id, c.course_id);
        if (!c.norm_name.empty())
            reg.nameTrie.insert(c.norm_name, c.course_id);
        return true;
    }

    // Chen 1 lop moi vao mang dayIndex[day] giu dung thu tu (credits, class_id).
    void insertIntoDayIndex(Registry &reg, int classIdx)
    {
        const ClassSection &cls = reg.classes[classIdx];
        int credits = reg.courses[*reg.courseIndex.find(cls.course_id)].credits;
        auto &arr = reg.dayIndex[cls.schedule.day];

        std::size_t pos = dsa::lowerBound(arr, classIdx, [&](int curIdx, int)
                                          {
        const ClassSection& cur = reg.classes[curIdx];
        int curCr = reg.courses[*reg.courseIndex.find(cur.course_id)].credits;
        return (curCr != credits) ? (curCr < credits) : (cur.class_id < cls.class_id); });
        arr.insert(arr.begin() + static_cast<std::ptrdiff_t>(pos), classIdx);
    }

    // Dung lai toan bo dayIndex[2..8] 1 lan sau khi nap CSV bang Merge Sort tu cai.
    void rebuildDayIndices(Registry &reg)
    {
        for (int d = 2; d <= 8; ++d)
            reg.dayIndex[d].clear();
        for (int i = 0; i < static_cast<int>(reg.classes.size()); ++i)
        {
            int d = reg.classes[i].schedule.day;
            if (d >= 2 && d <= 8)
                reg.dayIndex[d].push_back(i);
        }
        for (int d = 2; d <= 8; ++d)
        {
            dsa::mergeSort(reg.dayIndex[d], [&](int aIdx, int bIdx)
                           {
            const ClassSection& a = reg.classes[aIdx];
            const ClassSection& b = reg.classes[bIdx];
            int crA = reg.courses[*reg.courseIndex.find(a.course_id)].credits;
            int crB = reg.courses[*reg.courseIndex.find(b.course_id)].credits;
            return (crA != crB) ? (crA < crB) : (a.class_id < b.class_id); });
        }
    }

    bool addClass(Registry &reg, const ClassSection &cls, bool insertDayIdx, std::string *errOut)
    {
        KeyNormResult cId = normalizeKey(cls.class_id);
        KeyNormResult crsId = normalizeKey(cls.course_id);
        if (!cId.valid || !crsId.valid)
        {
            if (errOut)
                *errOut = "class_id hoac course_id khong hop le";
            return false;
        }
        int *crsIdx = reg.courseIndex.find(crsId.normalized);
        if (!crsIdx)
        {
            if (errOut)
                *errOut = "Khong ton tai course_id: " + crsId.normalized;
            return false;
        }
        if (reg.classIndex.contains(cId.normalized))
        {
            if (errOut)
                *errOut = "Trung class_id: " + cId.normalized;
            return false;
        }
        std::string gv = trimWhitespace(cls.lecturer);
        std::string room = trimWhitespace(cls.room);
        if (gv.empty() || room.empty() || !cls.schedule.isValid() || cls.max_capacity < 0)
        {
            if (errOut)
                *errOut = "Thong tin giang vien, phong, lich hoac si so khong hop le";
            return false;
        }

        ClassSection item;
        item.class_id = cId.normalized;
        item.course_id = crsId.normalized;
        item.lecturer = gv;
        item.schedule = cls.schedule;
        item.room = room;
        item.max_capacity = cls.max_capacity;
        item.is_added = cls.is_added;

        int idx = static_cast<int>(reg.classes.size());
        reg.classes.push_back(item);
        reg.classIndex.insertOrAssign(item.class_id, idx);

        Course &course = reg.courses[*crsIdx];
        course.classes.push_back(idx);
        ++course.open_class_count;

        if (insertDayIdx)
            insertIntoDayIndex(reg, idx);
        return true;
    }

    // Tinh lai toan bo bo dem phai sinh tu du lieu goc (EC32).
    void recomputeAllCounters(Registry &reg)
    {
        for (auto &c : reg.courses)
        {
            c.open_class_count = static_cast<int>(c.classes.size());
            c.total_waitlist = 0;
        }
        for (auto &cls : reg.classes)
        {
            cls.enrolled_count = 0;
            cls.special_count = 0;
            cls.waitlist_count = cls.waitlist.size();
            reg.courses[*reg.courseIndex.find(cls.course_id)].total_waitlist += cls.waitlist_count;
        }
        for (auto &st : reg.students)
        {
            st.current_credits = 0;
            for (const auto &en : st.enrollments)
            {
                st.current_credits += en.credits;
                ClassSection &cls = reg.classes[*reg.classIndex.find(en.class_id)];
                ++cls.enrolled_count;
                if (en.is_special)
                    ++cls.special_count;
            }
        }
    }

    ClassView buildClassView(const Registry &reg, int classIdx)
    {
        const ClassSection &cls = reg.classes[classIdx];
        const Course &crs = reg.courses[*reg.courseIndex.find(cls.course_id)];
        return ClassView{cls.class_id, cls.course_id, crs.course_name, crs.credits,
                         crs.department_code, cls.lecturer, cls.schedule, cls.room,
                         cls.max_capacity, cls.enrolled_count, cls.special_count, cls.is_added,
                         cls.availableSlots(), cls.waitlist_count};
    }

    StudentView buildStudentView(const Registry &reg, int studentIdx)
    {
        const Student &st = reg.students[studentIdx];
        StudentView v{st.student_id, st.full_name, st.email, st.major_code, st.cohort, st.current_credits, st.max_credits, {}, {}};

        for (const auto &en : st.enrollments)
        {
            const Course &crs = reg.courses[*reg.courseIndex.find(en.course_id)];
            v.enrolled.push_back({en.class_id, en.course_id, crs.course_name, en.credits, en.schedule,
                                  en.is_special, en.special_reason});
        }
        for (const auto &cid : st.waitlisted_class_ids)
        {
            const ClassSection &cls = reg.classes[*reg.classIndex.find(cid)];
            const dsa::WaitListEntry *w = cls.waitlist.wlFind(st.student_id);
            if (!w)
                continue;
            const Course &crs = reg.courses[*reg.courseIndex.find(cls.course_id)];
            v.waitlisted.push_back({cls.class_id, cls.course_id, crs.course_name, w->seq_no,
                                    w->timestamp});
        }
        return v;
    }

    // -------- 4 ham sua trang thai muc thap (giu dong bo nguon su that - D3 Muc 3.2) --------

    void enrollLowLevel(Registry &reg, int sIdx, int clsIdx, const std::string &enrolledAt,
                        bool isSpecial, const std::string &specialReason)
    {
        Student &st = reg.students[sIdx];
        ClassSection &cls = reg.classes[clsIdx];
        const Course &crs = reg.courses[*reg.courseIndex.find(cls.course_id)];

        st.enrollments.push_back({st.student_id, cls.class_id, cls.course_id, enrolledAt, isSpecial,
                                  isSpecial ? specialReason : "", cls.schedule, crs.credits});
        st.current_credits += crs.credits;
        ++cls.enrolled_count;
        if (isSpecial)
            ++cls.special_count;
    }

    bool unenrollLowLevel(Registry &reg, int sIdx, int clsIdx, Enrollment *removedOut)
    {
        Student &st = reg.students[sIdx];
        ClassSection &cls = reg.classes[clsIdx];
        int pos = findEnrollmentIndex(st, cls.class_id);
        if (pos < 0)
            return false;

        Enrollment en = st.enrollments[pos];
        st.enrollments.erase(st.enrollments.begin() + pos);
        st.current_credits -= en.credits;
        --cls.enrolled_count;
        if (en.is_special)
            --cls.special_count;
        if (removedOut)
            *removedOut = en;
        return true;
    }

    bool enqueueWaitingLowLevel(Registry &reg, int sIdx, int clsIdx, int64_t seqNo,
                                const std::string &timestamp)
    {
        Student &st = reg.students[sIdx];
        ClassSection &cls = reg.classes[clsIdx];
        if (!cls.waitlist.wlPushBack(st.student_id, seqNo, timestamp))
            return false;

        st.waitlisted_class_ids.push_back(cls.class_id);
        cls.waitlist_count = cls.waitlist.size();
        ++reg.courses[*reg.courseIndex.find(cls.course_id)].total_waitlist;
        return true;
    }

    bool removeWaitingLowLevel(Registry &reg, int sIdx, int clsIdx, dsa::WaitListEntry *removedOut)
    {
        Student &st = reg.students[sIdx];
        ClassSection &cls = reg.classes[clsIdx];
        if (!cls.waitlist.wlRemove(st.student_id, removedOut))
            return false;

        for (std::size_t i = 0; i < st.waitlisted_class_ids.size(); ++i)
        {
            if (st.waitlisted_class_ids[i] == cls.class_id)
            {
                st.waitlisted_class_ids.erase(st.waitlisted_class_ids.begin() +
                                              static_cast<std::ptrdiff_t>(i));
                break;
            }
        }
        cls.waitlist_count = cls.waitlist.size();
        --reg.courses[*reg.courseIndex.find(cls.course_id)].total_waitlist;
        return true;
    }

    // -------- Cac thao tac cot loi: Dang ky, Huy, Doi si so, Mo them lop --------

    OpResult registerClass(Registry &reg, const std::string &studentIdRaw,
                           const std::string &classIdRaw, const std::string &timestamp)
    {
        OpResult res;
        KeyNormResult sNorm = normalizeKey(studentIdRaw);
        KeyNormResult cNorm = normalizeKey(classIdRaw);
        if (sNorm.is_empty || cNorm.is_empty)
        {
            res.status = "INVALID_INPUT";
            res.message = "student_id hoac class_id rong";
            return res;
        }

        int *sIdxPtr = sNorm.valid ? reg.studentIndex.find(sNorm.normalized) : nullptr;
        if (!sIdxPtr)
        {
            res.status = "STUDENT_NOT_FOUND";
            res.message = "Khong tim thay sinh vien";
            return res;
        }
        int *clsIdxPtr = cNorm.valid ? reg.classIndex.find(cNorm.normalized) : nullptr;
        if (!clsIdxPtr)
        {
            res.status = "CLASS_NOT_FOUND";
            res.message = "Khong tim thay lop";
            return res;
        }

        int sIdx = *sIdxPtr, clsIdx = *clsIdxPtr;
        const Student &st = reg.students[sIdx];
        const ClassSection &cls = reg.classes[clsIdx];
        const Course &crs = reg.courses[*reg.courseIndex.find(cls.course_id)];

        // Thu tu kiem tra loi Output 3: RB6 -> RB3 -> RB4 -> RB5
        if (findEnrollmentIndex(st, cls.class_id) >= 0)
        {
            res.status = "ALREADY_ENROLLED";
            res.message = "Da ghi danh lop nay";
            return res;
        }
        if (cls.waitlist.wlContains(st.student_id))
        {
            res.status = "ALREADY_WAITLISTED";
            res.message = "Da o trong danh sach cho";
            return res;
        }
        if (isEnrolledInCourse(st, cls.course_id) || isWaitlistedInCourse(reg, st, cls.course_id))
        {
            res.status = "DUPLICATE_COURSE";
            res.message = "Da hoc hoac cho lop khac cung mon";
            return res;
        }
        std::string conflictId;
        if (findTimeConflict(st, cls.schedule, &conflictId))
        {
            res.status = "TIME_CONFLICT";
            res.conflict_class_id = conflictId;
            res.message = "Trung lich voi lop " + conflictId;
            res.suggestions = suggestAlternatives(reg, st.student_id, cls.course_id, cls.class_id).items;
            return res;
        }
        if (exceedsCreditLimit(st, crs.credits))
        {
            res.status = "CREDIT_LIMIT";
            res.message = "Vuot han muc tin chi";
            return res;
        }

        if (cls.enrolled_count < cls.max_capacity)
        {
            enrollLowLevel(reg, sIdx, clsIdx, timestamp, false, "");
            res.status = "ENROLLED";
            res.timestamp = timestamp;
            res.message = "Dang ky thanh cong";
            return res;
        }

        // Lop day (ke ca max_capacity = 0 hoac dang vuot si so SPECIAL) -> vao danh sach cho.
        int64_t seq = reg.next_seq_no++;
        enqueueWaitingLowLevel(reg, sIdx, clsIdx, seq, timestamp);
        res.status = "WAITLISTED";
        res.seq_no = seq;
        res.timestamp = timestamp;
        res.rank = reg.classes[clsIdx].waitlist_count;
        res.waitlist_total = reg.classes[clsIdx].waitlist_count;
        res.message = "Vao danh sach cho (Hang " + std::to_string(res.rank) + "/" +
                      std::to_string(res.waitlist_total) + ")";
        res.suggestions = suggestAlternatives(reg, st.student_id, cls.course_id, cls.class_id).items;
        return res;
    }

    OpResult dropClass(Registry &reg, const std::string &studentIdRaw, const std::string &classIdRaw,
                       const std::string &timestamp)
    {
        OpResult res;
        KeyNormResult sNorm = normalizeKey(studentIdRaw);
        KeyNormResult cNorm = normalizeKey(classIdRaw);
        if (sNorm.is_empty || cNorm.is_empty)
        {
            res.status = "INVALID_INPUT";
            return res;
        }

        int *sIdxPtr = sNorm.valid ? reg.studentIndex.find(sNorm.normalized) : nullptr;
        if (!sIdxPtr)
        {
            res.status = "STUDENT_NOT_FOUND";
            return res;
        }
        int *clsIdxPtr = cNorm.valid ? reg.classIndex.find(cNorm.normalized) : nullptr;
        if (!clsIdxPtr)
        {
            res.status = "CLASS_NOT_FOUND";
            return res;
        }

        if (!unenrollLowLevel(reg, *sIdxPtr, *clsIdxPtr))
        {
            res.status = "NOT_ENROLLED";
            res.message = "Sinh vien khong co dang ky hieu luc tai lop nay";
            return res;
        }
        // Chi xet don khi phat sinh cho trong that (EC28: lop 42/40 huy ve 41/40 chua don).
        if (reg.classes[*clsIdxPtr].enrolled_count < reg.classes[*clsIdxPtr].max_capacity)
        {
            res.promotion = fillVacancies(reg, *clsIdxPtr, timestamp);
        }
        res.status = "DROPPED";
        res.message = "Huy dang ky thanh cong";
        return res;
    }

    OpResult updateCapacity(Registry &reg, const std::string &classIdRaw, int newCapacity,
                            const std::string &timestamp)
    {
        OpResult res;
        KeyNormResult cNorm = normalizeKey(classIdRaw);
        if (cNorm.is_empty)
        {
            res.status = "INVALID_INPUT";
            return res;
        }

        int *clsIdxPtr = cNorm.valid ? reg.classIndex.find(cNorm.normalized) : nullptr;
        if (!clsIdxPtr)
        {
            res.status = "CLASS_NOT_FOUND";
            return res;
        }

        ClassSection &cls = reg.classes[*clsIdxPtr];
        if (newCapacity < 0 || newCapacity < cls.enrolled_count)
        {
            res.status = "INVALID_CAPACITY";
            res.message = "Si so moi khong hop le (< 0 hoac < so dang ghi danh)";
            return res;
        }
        cls.max_capacity = newCapacity;
        if (cls.enrolled_count < cls.max_capacity)
        {
            res.promotion = fillVacancies(reg, *clsIdxPtr, timestamp);
        }
        res.status = "CAPACITY_UPDATED";
        res.message = "Cap nhat si so thanh cong";
        return res;
    }

    OpResult openExtraClass(Registry &reg, const std::string &courseIdRaw,
                            const std::string &classIdRaw, const std::string &lecturerRaw,
                            const Schedule &schedule, const std::string &roomRaw, int maxCapacity)
    {
        OpResult res;
        KeyNormResult crsNorm = normalizeKey(courseIdRaw);
        KeyNormResult clsNorm = normalizeKey(classIdRaw);
        std::string gv = trimWhitespace(lecturerRaw);
        std::string room = trimWhitespace(roomRaw);

        if (crsNorm.is_empty || !clsNorm.valid || gv.empty() || room.empty())
        {
            res.status = "INVALID_INPUT";
            return res;
        }
        int *crsIdxPtr = crsNorm.valid ? reg.courseIndex.find(crsNorm.normalized) : nullptr;
        if (!crsIdxPtr)
        {
            res.status = "COURSE_NOT_FOUND";
            return res;
        }
        if (reg.classIndex.contains(clsNorm.normalized))
        {
            res.status = "DUPLICATE_CLASS_ID";
            return res;
        }
        if (maxCapacity < 1)
        {
            res.status = "INVALID_CAPACITY";
            return res;
        }
        if (!schedule.isValid())
        {
            res.status = "INVALID_SCHEDULE";
            return res;
        }

        const Course &crs = reg.courses[*crsIdxPtr];
        if (crs.total_waitlist <= reg.waitlist_threshold_k)
        {
            res.status = "WAITLIST_BELOW_THRESHOLD";
            return res;
        }
        if (countAddedClassesForCourse(reg, crs) >= reg.max_extra_classes_n)
        {
            res.status = "ADDED_CLASS_LIMIT_REACHED";
            return res;
        }

        ClassSection extra;
        extra.class_id = clsNorm.normalized;
        extra.course_id = crsNorm.normalized;
        extra.lecturer = gv;
        extra.schedule = schedule;
        extra.room = room;
        extra.max_capacity = maxCapacity;
        extra.is_added = true;

        addClass(reg, extra, true);
        res.status = "CLASS_CREATED";
        res.open_class_count = reg.courses[*crsIdxPtr].open_class_count;
        res.message = "Mo them lop thanh cong";
        return res;
    }

} // namespace core
