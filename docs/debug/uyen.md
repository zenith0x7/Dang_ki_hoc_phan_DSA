# Nhật ký debug – Nguyễn Vũ Phương Uyên

Mục mới nhất đặt ở trên.

## D15 – Thiếu ca kiểm tự động bỏ qua ứng viên không còn hợp lệ (EC13, EC31) trong bộ test D5 của hàng chờ

- **Hiện tượng:** Khi đối chiếu bảng `docs/test_matrix.md` với tệp `tests/test_d5_uyen.cpp` bản đầu, hai dòng `EC12–EC14` và `EC31` bị bỏ trống ở cột D5; chạy riêng `test_d5_uyen` chỉ kiểm cấu trúc `Waitlist` rời và rút tên chứ chưa kiểm luồng đôn tự động khi người đứng đầu hàng chờ không còn đủ điều kiện.
- **Tái hiện:** Mở bảng `test_matrix.md` bản nháp đầu tại dòng `EC12–EC14` và `EC31`, hoặc chạy riêng `test_d5_uyen` khi thử bỏ qua kiểm tra trùng lịch lúc đôn chờ.
- **Nguyên nhân:** Bản đầu của `test_d5_uyen.cpp` mới tập trung vào các phép toán mức đơn vị (`wlPushBack`, `wlPopFront`, `wlRemove`, `wlRank`) mà quên ghép ca tích hợp `dropClass -> fillVacancies` với kiểm tra lại `RB4`/`RB5`.
- **Cách sửa:** Viết thêm hàm `testSkipInvalidCandidateAndPromoteNext` trong `tests/test_d5_uyen.cpp` dựng kịch bản 4 người chờ (người 1 phát sinh trùng lịch, người 2 phát sinh vượt trần tín chỉ -> cả hai bị loại vào `evicted` và đôn người thứ 3 hợp lệ; sau đó kiểm tiếp `EC31` khi toàn bộ người còn lại đều không hợp lệ thì lớp trống và `waitlist_empty = true`), đồng thời cập nhật đầy đủ vào `docs/test_matrix.md`.
- **Test chặn lỗi quay lại:** `testSkipInvalidCandidateAndPromoteNext` và `testRejoinGoesToTailAndIndependentWaitlists` trong `tests/test_d5_uyen.cpp` (`Passed assertions: 40, Failed: 0`).

## D12 – Thử phá trên bản sao còn dính thư mục build cũ

- **Hiện tượng:** Lần thử phá đầu tiên trên bản sao dự án báo các lỗi giả đều lọt qua.
- **Tái hiện:** Chép dự án kèm `build/` cũ sang thư mục khác rồi đổi `int rank = 1;` thành `0` trong `Waitlist.h`.
- **Nguyên nhân:** `CMakeCache.txt` trong `build/` cũ vẫn trỏ về mã nguồn ở thư mục gốc nên tệp `Waitlist.h` vừa sửa không được biên dịch lại.
- **Cách sửa:** Xóa `build/` trước khi cấu hình mới hoặc thử phá ngay trên nhánh nháp và hoàn tác bằng `Discard changes` trên GitHub Desktop.
- **Test chặn lỗi quay lại:** Đổi `int rank = 1;` thành `int rank = 0;` trong `include/dsa/Waitlist.h` rồi dịch lại -> `test_d5_uyen.exe` báo đỏ ngay với `Failed: 7`.
- **Xác nhận:** Đã tự tái hiện trên máy ngày 22/12/2026 (`Failed: 7` khi phá; hoàn tác xong đạt `Passed assertions: 40, Failed: 0`).

## D11 – Đối chứng chèn cuối hàng chờ chưa kiểm trùng mã sinh viên

- **Hiện tượng:** Bản `bench_waitlist.cpp` đầu tiên cho kết quả mảng `vector` chèn cuối nhanh hơn `Waitlist` nhiều lần.
- **Tái hiện:** Xem vòng đo `push_back` cũ: phía `vector` gọi thẳng `vec.push_back(...)`, trong khi `Waitlist::wlPushBack` phải tra bảng băm `posByStudent` để chặn một sinh viên xếp hàng chờ 2 lần trong cùng một lớp (`RB6`).
- **Nguyên nhân:** Phía đối chứng `vector` bỏ qua bước kiểm tra trùng mã sinh viên nên làm ít việc hơn cấu trúc của nhóm.
- **Cách sửa:** Cho nhánh `vector` cũng kiểm tra `timViTriVector(vec, sid) < 0` trước khi `push_back` trong `bench/bench_waitlist.cpp`.
- **Test chặn lỗi quay lại:** Ở mốc `100.000` phần tử, `PushBack` của `Waitlist` chỉ tốn trung vị `0,338 us` ($O(1)$ nhờ bảng băm) so với `122,971 us` của `vector` ($O(w)$ phải dò trùng), nhanh hơn hơn `360` lần và `Ordering correctness: PASS`.
- **Xác nhận:** Đã chạy `.\build\bench_runner.exe --waitlist` ngày 22/12/2026, kết quả khớp phân tích lý thuyết $O(1)$ so với $O(w)$.

## D10 – Xem thứ hạng chờ trên danh sách liên kết chậm hơn quét mảng liên tiếp

- **Hiện tượng:** Trong bảng đo `bench_runner --waitlist`, thao tác `Rank(mid)` trên `Waitlist` chậm hơn khoảng `1,2`–`1,8` lần so với quét mảng `vector` (`23 us` so với `19 us` ở 10K; `368 us` so với `207 us` ở 100K).
- **Tái hiện:** Chạy `.\build\bench_runner.exe --waitlist` và xem hai dòng `Rank(mid) - Waitlist` và `Rank(mid) - Vector`.
- **Nguyên nhân:** Cả hai cách đều duyệt qua `r` người đứng trước ($O(r)$), nhưng `vector` nằm liền kề trên bộ nhớ còn `Waitlist` đi theo chỉ số `next` giữa các nút (sau khi có xóa/chèn thì thứ tự nút không còn hoàn toàn tuần tự như mảng phẳng).
- **Cách sửa:** Giữ nguyên thiết kế như đã phân tích đánh đổi ở D3 Mục 6.1: thực tế hàng chờ một lớp học phần chỉ vài chục đến vài trăm sinh viên (tốn chưa tới vài micro giây), đổi lại hai thao tác cốt lõi trong giờ cao điểm là đôn đầu hàng (`0,174 us` so với `307,463 us`) và rút giữa hàng (`0,319 us` so với `266,281 us`) nhanh hơn mảng từ `800` đến hơn `1.700` lần.
- **Test chặn lỗi quay lại:** `bench_waitlist.cpp` đo đủ cả 4 nhóm thao tác (`PushBack`, `PopFront`, `RemoveMid`, `Rank(mid)`) và kiểm `wlCheck()` sau mỗi lượt.
- **Xác nhận:** Đã chạy kiểm chứng ngày 22/12/2026 trên cả hai mốc `10.000` và `100.000`.
