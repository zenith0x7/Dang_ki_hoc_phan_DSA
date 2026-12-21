#ifndef PERSISTENCE_CSV_STORE_H
#define PERSISTENCE_CSV_STORE_H

#include <string>
#include <vector>

#include "core/Registry.h"

namespace persistence {

struct LoadReport {
    bool ok = false;
    int students_loaded = 0;
    int courses_loaded = 0;
    int classes_loaded = 0;
    int enrollments_loaded = 0;
    int waitlist_loaded = 0;
    int rows_skipped = 0;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
};

struct SaveReport {
    bool ok = false;
    std::string error;
};

// Loads 5 CSV files (config.csv, students.csv, courses.csv, classes.csv, enrollments.csv)
// in strict order S -> R -> C -> Enrollment -> WaitListEntry with EC03, EC29, EC30, EC32 checks.
LoadReport loadCsv(core::Registry& reg, const std::string& dirPath);

// Saves full Registry state to 5 CSV files (including next_seq_no, is_added, is_special,
// special_reason, seq_no, timestamp per RB10).
SaveReport saveCsv(const core::Registry& reg, const std::string& dirPath);

}  // namespace persistence

#endif  // PERSISTENCE_CSV_STORE_H
