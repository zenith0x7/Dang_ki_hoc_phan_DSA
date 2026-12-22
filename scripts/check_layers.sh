#!/usr/bin/env bash
# Kiem tra tach 3 tang (D3 Muc 3, de bai Muc 7): Presentation -> DSA Core -> Persistence.
# 1) Tang Core (include/dsa, include/core, src/core) khong doc/ghi tep, khong in ra man hinh,
#    khong goi persistence hay CLI.
# 2) Persistence chi cong bo loadCsv / saveCsv, khong dung CSDL hay cau truc tra cuu rieng.
# 3) Core khong dung container/thuat toan STL bi cam (map, set, sort, lower_bound...).
set -u
cd "$(dirname "$0")/.."
fail=0
check() {  # check <mo ta> <pattern> <thu muc...>
    local desc="$1" pat="$2"; shift 2
    local hits
    hits=$(grep -rnE "$pat" "$@" 2>/dev/null)
    if [ -n "$hits" ]; then echo "[FAIL] $desc"; echo "$hits"; fail=1; else echo "[OK]   $desc"; fi
}
CORE="include/dsa include/core src/core"
check "Core khong include <fstream>/<iostream>/<cstdio>"      '#include <(fstream|iostream|cstdio)>' $CORE
check "Core khong goi tang persistence hoac CLI"             '#include "(persistence|cli)/' $CORE
check "Core khong dung std::map/set/list/deque/queue/sort..." 'std::(map|unordered_map|set|unordered_set|multimap|list|deque|queue|priority_queue|sort|stable_sort|lower_bound|upper_bound|binary_search)\b' $CORE
check "Persistence khong dung SQL/CSDL"                       '(sqlite|SELECT |ORDER BY)' src/persistence include/persistence
check "Persistence khong dung container tra cuu cua STL"      'std::(map|unordered_map|set|sort)\b' src/persistence include/persistence
api=$(grep -cE '^(LoadReport|SaveReport) (loadCsv|saveCsv)\(' include/persistence/CsvStore.h)
if [ "$api" = "2" ]; then echo "[OK]   Persistence chi cong bo 2 ham loadCsv / saveCsv"; else echo "[FAIL] CsvStore.h cong bo $api ham load/save"; fail=1; fi
exit $fail
