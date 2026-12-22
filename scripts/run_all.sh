#!/usr/bin/env bash
# Chạy từ thư mục gốc repo (Git Bash trên Windows):  bash scripts/run_all.sh
# Build Release, chạy test, kiểm tra 3 tầng, chạy benchmark 5 lượt, lấy trung vị.
# Mọi log nằm trong results/<ngày-giờ>-<commit>/ để commit làm bằng chứng.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"

if [ -n "$(git status --porcelain --untracked-files=no)" ]; then
  echo "Còn thay đổi chưa commit, dừng lại."; exit 1
fi

# Windows + MinGW: dùng Ninja nếu có, nếu không thì MinGW Makefiles (CMake mặc định chọn NMake).
if [ -z "${CMAKE_GENERATOR:-}" ]; then
  if command -v ninja >/dev/null 2>&1; then export CMAKE_GENERATOR=Ninja
  elif command -v mingw32-make >/dev/null 2>&1; then export CMAKE_GENERATOR="MinGW Makefiles"
  fi
fi

PY=python3; command -v python3 >/dev/null 2>&1 || PY=python
sha=$(git rev-parse --short HEAD)
out="results/$(date +%Y%m%d-%H%M)-$sha"
bdir=build-bench
mkdir -p "$out"

{
  echo "commit: $sha"
  uname -a
  cmake --version | head -n 1
  grep -m1 'model name' /proc/cpuinfo || true
  grep MemTotal /proc/meminfo || true
} > "$out/machine.txt"

rm -rf "$bdir"
cmake -S . -B "$bdir" -DCMAKE_BUILD_TYPE=Release 2>&1 | tee "$out/configure.log"
grep -m1 'CXX compiler identification' "$out/configure.log" >> "$out/machine.txt" || true
cmake --build "$bdir" --config Release 2>&1 | tee "$out/build.log"
ctest --test-dir "$bdir" -C Release --output-on-failure 2>&1 | tee "$out/ctest.log"
bash scripts/check_layers.sh 2>&1 | tee "$out/check_layers.log"

bench=$(find "$bdir" -type f \( -name bench_runner -o -name bench_runner.exe \) | head -n 1)
for i in 1 2 3 4 5; do
  echo "Lượt đo $i/5 ..."
  "$bench" > "$out/bench_$i.log" 2>&1
done
grep -h '^CSV,' "$out"/bench_*.log | tr -d '\r' > "$out/raw.csv"

# Cách đối chứng phải trả cùng kết quả với cấu trúc của nhóm; lệch là dừng.
if grep -q '_MISMATCH' "$out/raw.csv"; then
  echo "LỖI: có phép đo cho kết quả lệch với cách đối chứng:"; grep '_MISMATCH' "$out/raw.csv"; exit 1
fi
"$PY" scripts/median.py "$out/raw.csv" > "$out/summary.csv"
echo "Xong: $out (summary.csv là trung vị 5 lượt)"
