# Nhật ký debug – Lê Hoàng Vinh

Mục mới nhất đặt ở trên.

## D14 – Lọc lớp trên giao diện Web bị ép nhảy sang Thứ 2 khi để chế độ "Tất cả" và gán sai kiểu trả về ở test YCĐX2

- **Hiện tượng:** (1) Trên cổng Sinh viên, khi để bộ chọn thứ ở `"Tất cả"` (`day = 0`), nhập lọc tín chỉ hoặc mã khoa rồi bấm `Lọc`, giao diện tự nhảy sang tab `T2` làm ẩn hết các lớp từ Thứ 3 đến Chủ nhật. (2) Khi viết test bổ sung cho `suggestAlternatives` (`YCĐX2`), gán kết quả vào `FilterResult` làm trình biên dịch báo lỗi không tương thích kiểu.
- **Tái hiện:** (1) Đăng nhập cổng Sinh viên, giữ nút `"Tất cả"`, gõ khoa `FIT` rồi bấm `Lọc` ở bản `app.js` trước commit `c2f4019`. (2) Khai báo `FilterResult kq = suggestAlternatives(reg, "SV1", "C1");` rồi chạy `cmake --build build --target test_d5_vinh`.
- **Nguyên nhân:** (1) Hàm `filterClasses` của tầng C++ (`MC2(a)`) kiểm tra chặt `day < 2 || day > 8` trả `INVALID_PARAMETER` theo `EC17`, nên bản JS cũ ép gán `selectedDay = 2` trước khi gọi CLI. (2) Dù `MC2(a)` và `YCĐX2` dùng chung `ClassSlotComparator` và `mergeSort`, tầng Core định nghĩa hai struct kết quả tách biệt là `FilterResult` và `SuggestAlternativesResult` trong `include/core/Registry.h`.
- **Cách sửa:** (1) Trong `frontend/app.js` (commit `c2f4019`, PR #16), tách nhánh `selectedDay === 0` lọc trên danh sách toàn tuần giữ đúng thứ tự giảm dần `available_slots`, chỉ gọi lệnh `filter` C++ khi sinh viên chọn cụ thể `Thứ 2..CN`. (2) Dùng đúng kiểu `SuggestAlternativesResult` trong `tests/test_d5_vinh.cpp` và bổ sung hàm `testSingleCreditDeptAndWaitlistNoConflict`.
- **Test chặn lỗi quay lại:** `testSingleCreditDeptAndWaitlistNoConflict` và `testSuggestAllFullEC19` trong `tests/test_d5_vinh.cpp` kiểm tra lọc 1 mức tín chỉ `[3, 3]`, mã khoa chữ thường `" fit "`, lớp mới mở bằng `openExtraClass`, lớp `WAITLISTED` không gây trùng giờ và đổi ca `YCĐX2`.

## D12 – Thử phá trên bản sao còn dính thư mục build cũ

- **Hiện tượng:** Lần thử phá đầu tiên trên bản sao dự án báo các lỗi giả đều lọt qua.
- **Tái hiện:** Chép thư mục dự án kèm `build/` cũ sang chỗ khác rồi sửa `Algorithms.h` và chạy `cmake --build`.
- **Nguyên nhân:** `CMakeCache.txt` trong `build/` cũ vẫn trỏ về thư mục nguồn ban đầu nên thay đổi mới không được dịch vào file `.exe`.
- **Cách sửa:** Xóa `build/` khi sang thư mục mới, hoặc thử phá trực tiếp rồi hoàn tác ngay bằng `Discard changes` trên GitHub Desktop.
- **Test chặn lỗi quay lại:** Thử phá điều kiện trộn trong `include/dsa/Algorithms.h` trên thư mục sạch -> `test_d5_vinh.exe` báo đỏ `Failed: 2` ngay lập tức.
- **Xác nhận:** Đã tự chạy tái hiện trên máy ngày 22/12/2026 (`ketQua (DBCA) != string("BDAC")`, `Failed: 2`; khôi phục xong đạt `Passed assertions: 23, Failed: 0`).

## D07 – Benchmark Merge Sort cũ sắp cả struct chứa chuỗi thay vì mảng chỉ số

- **Hiện tượng:** Bản `bench_mc2a_sort.cpp` đầu tiên đo `dsa::mergeSort` chậm hơn `std::stable_sort` từ 2 đến 3 lần.
- **Tái hiện:** Xem mã `bench_mc2a_sort.cpp` bản D4 cũ: tạo mảng `vector<SortItem>` có trường `std::string class_id` rồi truyền trực tiếp vào `mergeSort`.
- **Nguyên nhân:** Mỗi bước gán vào mảng phụ `aux` của `mergeSort` phải cấp phát và chép chuỗi `std::string`, trong khi code thật ở `RegistryMC2a.cpp` và `RegistryYC2.cpp` chỉ sắp xếp mảng chỉ số nguyên `vector<int>` với `ClassSlotComparator` (4 byte mỗi phần tử, không chép chuỗi).
- **Cách sửa:** Đổi `bench/bench_mc2a_sort.cpp` sang sắp xếp đúng mảng chỉ số `vector<int>` cùng `ClassSlotComparator{&reg}` trên 4 phân bố `MS1–MS4` qua 5 lượt đo.
- **Test chặn lỗi quay lại:** Benchmark tự so sánh kết quả mảng chỉ số sau `mergeSort` với `std::stable_sort` và in `Ordering correctness: PASS` (tốc độ `MS1` ở `100.000` lớp đạt trung vị `10.709,6 us`, tương đương `10.807,3 us` của `std::stable_sort`, riêng `MS4` đã sắp sẵn chỉ tốn `2.714,2 us`).
- **Xác nhận:** Đã biên dịch và chạy `.\build\bench_runner.exe --mc2a` ngày 22/12/2026, cả 3 mốc `1.000`, `10.000`, `100.000` đều đạt `Ordering correctness: PASS`.

## D04 – Đối chứng quét tuần tự ở benchmark MC2(a) chưa dựng ClassView đầy đủ

- **Hiện tượng:** Ở bản đo `MC2(a)` cũ khi truy vấn không lọc khoa (số lớp khớp lớn), chênh lệch giữa cách dùng chỉ mục `dayIndex` và cách quét thô chưa phản ánh công bằng.
- **Tái hiện:** So hai nhánh đo trong `bench_mc2a_sort.cpp` bản cũ: `filterClasses` phải dựng đầy đủ mảng `vector<ClassView>` để trả về, trong khi nhánh quét thô chỉ dừng ở mảng chỉ số `vector<int>`.
- **Nguyên nhân:** Phía đối chứng bỏ qua bước gọi `buildClassView` cho từng lớp khớp và chỉ đo trên 1 câu truy vấn cố định.
- **Cách sửa:** Cho nhánh quét tuần tự dựng cùng `vector<ClassView>` như `filterClasses` và đo trung bình trên 60 truy vấn ngẫu nhiên cho cả hai trường hợp có lọc khoa và không lọc khoa.
- **Test chặn lỗi quay lại:** Đối chiếu tổng số lớp khớp giữa hai cách sau mỗi lượt đo, in `Filter correctness: PASS` (khi có lọc khoa ở 100K, `Indexed` đạt `423,0 us` so với `954,1 us` của quét tuần tự, nhanh gấp `2,26x`).
- **Xác nhận:** Đã tự chạy kiểm chứng `.\build\bench_runner.exe --mc2a` ngày 22/12/2026, cả hai mốc 10K và 100K đều in `Filter correctness: PASS`.

## D02 – Lỗi mất tính ổn định của Merge Sort lọt qua bộ test D4 cũ

- **Hiện tượng:** Khi cố tình đổi điều kiện trộn trong `include/dsa/Algorithms.h` từ `if (!comp(arr[j], arr[i]))` thành `if (comp(arr[i], arr[j]))` (làm Merge Sort lấy phần tử nửa phải trước khi hai khóa bằng nhau -> mất tính ổn định), bộ test D4 cũ (`test_mc2a_yc2`) vẫn báo xanh `Failed: 0`.
- **Tái hiện:** Sửa dòng 26 của `include/dsa/Algorithms.h` như trên rồi chạy riêng `test_mc2a_yc2.exe`.
- **Nguyên nhân:** `ClassSlotComparator` trong nghiệp vụ dùng cặp khóa `(available_slots, class_id)` mà `class_id` là duy nhất theo `RB1`, nên không bao giờ xuất hiện hai phần tử bằng nhau hoàn toàn trong `test_mc2a_yc2`.
- **Cách sửa:** Viết hàm `testStabilityAndSmallInputs` trong `tests/test_d5_vinh.cpp` dùng hàm so sánh chỉ theo khóa số (`nhoHonTheoKhoa`) trên bộ mẫu `{{2,'A'},{1,'B'},{2,'C'},{1,'D'}}` và mảng 200 phần tử trùng khóa dày.
- **Test chặn lỗi quay lại:** Khi cài lại lỗi trên, `test_d5_vinh.exe` bắt lỗi ngay tại dòng kiểm `"BDAC"` (ra `"DBCA"`, `Failed: 2` — dùng chụp ảnh H4).
- **Xác nhận:** Đã tự tái hiện và chụp kiểm tra ngày 22/12/2026 trên máy cá nhân.
