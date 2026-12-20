#include "core/Registry.h"

#include "core/TextNormalizer.h"

namespace core {

// MC1-L: Tra cuu 1 lop theo class_id trong O(1) trung binh.
LookupClassResult findClass(const Registry& reg, const std::string& classIdRaw) {
    LookupClassResult res;
    KeyNormResult norm = normalizeKey(classIdRaw);
    if (norm.is_empty) { res.status = "INVALID_INPUT"; res.message = "class_id rong"; return res; }
    const int* idx = norm.valid ? reg.classIndex.find(norm.normalized) : nullptr;
    if (!idx) { res.status = "NOT_FOUND"; res.message = "Khong ton tai lop"; return res; }
    res.status = "FOUND";
    res.data = buildClassView(reg, *idx);
    return res;
}

// MC1-S: Tra cuu 1 ho so sinh vien theo student_id trong O(1) trung binh.
LookupStudentResult findStudent(const Registry& reg, const std::string& studentIdRaw) {
    LookupStudentResult res;
    KeyNormResult norm = normalizeKey(studentIdRaw);
    if (norm.is_empty) { res.status = "INVALID_INPUT"; res.message = "student_id rong"; return res; }
    const int* idx = norm.valid ? reg.studentIndex.find(norm.normalized) : nullptr;
    if (!idx) { res.status = "NOT_FOUND"; res.message = "Khong ton tai sinh vien"; return res; }
    res.status = "FOUND";
    res.data = buildStudentView(reg, *idx);
    return res;
}

}  // namespace core
