# Nhật ký debug – Trần Văn Tú

Mục mới nhất đặt ở trên.

## D17 – Đẩy nhầm 3 commit D5 trực tiếp vào nhánh main không qua Pull Request

- **Hiện tượng:** Ngày 22/12/2026, ba commit D5 (`83d2bc4`, `c322800`, `d0c418c`) xuất hiện thẳng trên nhánh `main` của GitHub khi chưa qua nhánh riêng, chưa chạy CI kiểm tra trước và chưa có thành viên khác duyệt chéo.
- **Tái hiện:** Mở lịch sử commit của nhánh `main` trên repo `zenith0x7/Dang_ki_hoc_phan_DSA` tại các mốc từ `83d2bc4` đến `e00abb3`.
- **Nguyên nhân:** Khi thao tác đẩy code, nhánh hiện tại vẫn đang để ở `main` thay vì tạo nhánh riêng `d5/tu`, dẫn tới commit và push ghi thẳng vào nhánh chính của cả nhóm.
- **Cách sửa:** Tạo 3 commit Revert (`fb2e169`, `673fc32`, `e00abb3`) để hoàn nguyên `main` về đúng mốc sạch `0f91e91`; sau đó trên GitHub Desktop luôn kiểm tra ô `Current branch` và tạo nhánh mới `d5/tu` trước khi chép file và mở Pull Request.
- **Test chặn lỗi quay lại:** Kiểm tra cột `Current branch` trên GitHub Desktop không phải `main` trước mọi thao tác commit; bật job `build-and-test` và `sanitizers` trong `.github/workflows/ci.yml` chạy tự động trên mọi Pull Request vào `main`.

## D12 – Thử phá trên bản sao còn dính thư mục build cũ

- **Hiện tượng:** Lần thử phá đầu tiên trên bản sao dự án báo các lỗi giả đều lọt qua.
- **Tái hiện:** Chép thư mục dự án kèm `build/` cũ sang thư mục khác rồi sửa `RegistryYC5.cpp`.
- **Nguyên nhân:** `CMakeCache.txt` trong `build/` cũ vẫn trỏ về thư mục nguồn ban đầu nên tệp vừa sửa không được biên dịch lại.
- **Cách sửa:** Xóa `build/` khi sang thư mục mới hoặc thử phá trên nhánh nháp rồi dùng `Discard changes` trên GitHub Desktop.
- **Test chặn lỗi quay lại:** Thử đổi `findEnrollmentIndex(st, cls.class_id) >= 0` thành `> 0` trong `src/core/RegistryYC5.cpp` -> `test_d5_tu.exe` báo `Failed: 1` (trả về `DUPLICATE_COURSE` thay vì `ALREADY_ENROLLED`).
- **Xác nhận:** Đã tự chạy tái hiện ngày 22/12/2026 (`Failed: 1` khi phá; khôi phục xong đạt `Passed assertions: 42, Failed: 0`).

## D08 – Benchmark nạp CSV cũ chưa sinh bản ghi đăng ký và hàng chờ thật

- **Hiện tượng:** Bản `bench_load.cpp` cũ chỉ đo ở mốc `1.000` và `10.000` lớp mà tệp `enrollments.csv` sinh ra rỗng (0 lượt đăng ký, 0 lượt chờ).
- **Tái hiện:** Xem `populateSyntheticClasses` được gọi trong `bench_load.cpp` bản cũ: hàm này chỉ gán con số `enrolled_count` chứ không tạo bản ghi `Enrollment` của sinh viên, nên khi `saveCsv` ghi ra đĩa thì `enrollments.csv` không có dòng dữ liệu nào.
- **Nguyên nhân:** Dùng chung bộ sinh của truy vấn đọc `MC1`/`MC2(a)` cho bài đo lưu trữ CSV.
- **Cách sửa:** Viết hàm `populateBulkDataset` tạo đủ 5 thực thể hợp lệ (học phần, lớp học, sinh viên, các bản ghi đăng ký chính thức khác ngày không vượt sĩ số và các bản ghi xếp hàng chờ ở lớp đã đầy), đo 5 lượt ở cả `10.000` và `100.000` lớp.
- **Test chặn lỗi quay lại:** `bench/bench_load.cpp` kiểm tra `lr.ok`, `lr.rows_skipped == 0` và `lr.classes_loaded == n` sau mỗi lượt nạp, in `Round-trip correctness: PASS`.
- **Xác nhận:** Đã chạy `.\build\bench_runner.exe --load` ngày 22/12/2026: mốc 10K nạp trung vị `53,0 ms`, mốc 100K nạp trung vị `531,8 ms` (tăng ~10 lần đúng tuyến tính theo kích thước dữ liệu), `Round-trip correctness: PASS`.

## D03 – Đọc phần tử đầu khi danh sách gợi ý rỗng làm crash bộ test khi cài lỗi giả

- **Hiện tượng:** Khi thử đổi `<` thành `<=` trong `Schedule::overlaps` (`Models.h`), `test_register_yc5` bản cũ bị dừng đột ngột thay vì in kết quả `[FAIL]`.
- **Tái hiện:** Cài lỗi giả vào `Models.h` rồi chạy `test_register_yc5` trước khi thêm điều kiện kiểm rỗng.
- **Nguyên nhân:** Hai chỗ trong `test_register_yc5.cpp` đọc thẳng `tc.suggestions[0]` và `w1.suggestions[0]` khi vector `suggestions` bị rỗng dưới lỗi giả.
- **Cách sửa:** Thêm kiểm tra `if (!tc.suggestions.empty())` và `if (!w1.suggestions.empty())` trước khi đọc phần tử đầu.
- **Test chặn lỗi quay lại:** Cài lại lỗi giả ở `Models.h` thì `test_register_yc5` chạy hết chương trình và in đúng số phép kiểm thất bại.
- **Xác nhận:** Đã kiểm tra lại trên `test_register_yc5` và `test_d5_tu` ngày 22/12/2026, chạy ổn định không còn lỗi truy cập bộ nhớ.
