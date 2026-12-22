# Nhật ký debug – Nguyễn Văn Thiện Quý

Mục mới nhất đặt ở trên.

## D13 – PR #18 bị đỏ CI do mở trước khi nhánh phụ thuộc kịp merge vào main

- **Hiện tượng:** Khi đẩy nhánh `d5/quy` mở PR #18 trên GitHub ngày 22/12/2026, hệ thống GitHub Actions báo đỏ ở bước biên dịch `bench_runner`.
- **Tái hiện:** Biên dịch `bench/bench_mc1.cpp` của nhánh `d5/quy` trên nền `main` khi PR #17 của An chưa được merge.
- **Nguyên nhân:** `bench_mc1.cpp` gọi hai hàm dùng chung `populateSyntheticStudents` và `emit` được khai báo trong `bench/bench_data_gen.h` thuộc PR #17 của An, trong khi nhánh `d5/quy` tách ra từ `main` cũ chưa có hai hàm này.
- **Cách sửa:** Thực hiện merge đúng thứ tự phụ thuộc (merge PR #17 của An vào `main` trước, sau đó trên GitHub Desktop chọn nhánh `d5/quy` -> `Branch -> Update from main` rồi `Push origin` để CI chạy lại).
- **Test chặn lỗi quay lại:** Ghi rõ thứ tự ghép nhánh trong hướng dẫn nhóm và kiểm tra job `build-and-test` trên GitHub Actions phải tích xanh trước khi merge.

## D12 – Thử phá trên bản sao còn dính thư mục build cũ

- **Hiện tượng:** Lần thử phá đầu tiên trên bản chép sang thư mục khác báo các lỗi giả đều lọt qua.
- **Tái hiện:** Chép nguyên thư mục dự án kèm `build/` cũ sang thư mục khác rồi cài lỗi giả vào `RegistryYC1.cpp`.
- **Nguyên nhân:** `CMakeCache.txt` trong `build/` cũ vẫn trỏ về mã nguồn ở thư mục gốc nên tệp bị sửa không được dịch lại.
- **Cách sửa:** Xóa `build/` trước khi cấu hình lại, hoặc thử phá ngay trên nhánh nháp và hoàn tác bằng `Discard changes` trên GitHub Desktop.
- **Test chặn lỗi quay lại:** Thử đổi `newCls.availableSlots() <= 0` thành `< 0` trong `src/core/RegistryYC1.cpp`, `test_d5_quy` bắt lỗi ngay với `Failed: 4`.
- **Xác nhận:** Đã tự tái hiện lỗi giả trên máy ngày 22/12/2026 (`test_d5_quy` báo `Failed: 4` khi phá và `Passed assertions: 64, Failed: 0` sau khi hoàn tác).

## D09 – Quét tuần tự MC1 nhảy vọt thời gian từ mốc 30.000 lớp do tràn cache CPU

- **Hiện tượng:** Khi số lớp tăng 10 lần từ `10.000` lên `100.000`, thời gian quét tuần tự không tăng 10 lần mà tăng hơn 24 lần (từ khoảng `7,0 us` lên `170,5 us` mỗi truy vấn); riêng từ `10.000` lên `30.000` lớp (gấp 3 lần) đã nhảy từ `7,0 us` lên `35,9 us` (hơn 5 lần).
- **Tái hiện:** Chạy `.\build\bench_runner.exe --mc1` ở ba mốc `10.000`, `30.000` và `100.000`.
- **Nguyên nhân:** Mỗi bản ghi `ClassSection` kèm hàng chờ nội bộ chiếm vài trăm byte; ở mốc `30.000`–`100.000` lớp, toàn bộ mảng vượt khỏi vùng nhớ đệm L2 của CPU nên mỗi bước quét phải đọc từ L3/RAM chậm hơn nhiều, trong khi `HashTable` chỉ truy cập trực tiếp 1 bucket nên giữ ổn định ~`0,19`–`0,35 us`.
- **Cách sửa:** Giữ cả 3 mốc `10.000`, `30.000`, `100.000` trong `bench/bench_mc1.cpp` để thấy rõ bước nhảy bộ nhớ đệm và giải thích trong báo cáo D5.
- **Test chặn lỗi quay lại:** `bench_runner --mc1` tự kiểm đối chiếu số lượt tìm thấy giữa `HashTable` và quét tuần tự (`Lookup correctness: PASS`).
- **Xác nhận:** Đã chạy kiểm chứng ngày 22/12/2026, cả 3 mốc đều in `Lookup correctness: PASS` (tốc độ gấp `37x` ở 10K, `115x` ở 30K và `482x` ở 100K).

## D03 – Đọc phần tử đầu khi danh sách gợi ý rỗng làm crash bộ test khi cài lỗi giả

- **Hiện tượng:** Khi thử cài lỗi giả vào `Schedule::overlaps` (đổi `<` thành `<=`), chương trình test cũ bị dừng đột ngột thay vì in dòng `[FAIL]` và thống kê cuối cùng.
- **Tái hiện:** Đổi `<` thành `<=` trong `include/core/Models.h` rồi chạy `test_hashtable_mc1_yc1` hoặc `test_register_yc5` bản chưa chặn rỗng.
- **Nguyên nhân:** Khi ca học nối tiếp bị coi nhầm là trùng giờ, danh sách `suggestions` trả về rỗng nhưng test cũ truy cập thẳng `suggestions[0].class_id` làm đọc ngoài phạm vi vector.
- **Cách sửa:** Luôn kiểm tra `!suggestions.empty()` sau `CHECK_EQ(suggestions.size(), ...)` trước khi đọc `suggestions[0]`.
- **Test chặn lỗi quay lại:** Cài lại lỗi giả ở `Models.h`, chương trình test chạy trọn vẹn đến `finishSuite` và báo số phép kiểm `Failed` rõ ràng, không còn bị crash.
- **Xác nhận:** Đã rà soát và chạy kiểm tra lại ngày 22/12/2026 trên `test_hashtable_mc1_yc1` và `test_d5_quy`, đạt 100% an toàn bộ nhớ.
