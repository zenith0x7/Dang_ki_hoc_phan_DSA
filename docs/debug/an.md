# Nhật ký debug – Phan Võ Thanh An

Mục mới nhất đặt ở trên.

## D16 – Gõ dính ký tự trong bảng kiểm 134 chữ tiếng Việt có dấu

- **Hiện tượng:** Khi viết hàm `testEveryVietnameseLetterNFCAndNFD` gom 7 nhóm nguyên âm để kiểm đủ 134 chữ cái tiếng Việt có dấu, phép kiểm số lượng nhóm `'u'` báo đỏ `23 != 22` và tổng số chữ ra `135 != 134`.
- **Tái hiện:** Đặt chuỗi mẫu nhóm `'u'` có từ `"ưu"` thay vì chữ đơn `"ư"` rồi chạy `test_d5_an`.
- **Nguyên nhân:** Khi gõ tiếng Việt theo thói quen, chữ `"ư"` bị gõ dính thành `"ưu"` (2 ký tự `'ư'` và `'u'`), làm `normalizeSearch` chuẩn hóa ra `"uu"` dài 2 ký tự trong cùng một vị trí.
- **Cách sửa:** Sửa lại đúng chữ đơn `"ư"` trong mảng `bang[5]` của `tests/test_d5_an.cpp`, đồng thời bổ sung hàm `testUppercaseAccentedAndLimitOne` kiểm tra chữ in hoa có dấu (`"CẤU TRÚC"`), giới hạn `K = 1` và đồng bộ `open_class_count` sau `openExtraClass`.
- **Test chặn lỗi quay lại:** `testEveryVietnameseLetterNFCAndNFD` kiểm từng nhóm nguyên âm (`34, 2, 22, 10, 34, 22, 10`) và khóa `CHECK_EQ(tong, 134)`.

## D12 – Thử phá trên bản sao còn dính thư mục build cũ

- **Hiện tượng:** Lần thử phá đầu tiên trên bản chép sang thư mục khác báo các lỗi giả đều lọt qua.
- **Tái hiện:** Chép nguyên thư mục dự án kèm thư mục `build/` cũ sang vị trí mới rồi sửa mã nguồn và gọi `cmake --build`.
- **Nguyên nhân:** `CMakeCache.txt` trong `build/` cũ vẫn trỏ về đường dẫn mã nguồn gốc nên tệp vừa sửa không được biên dịch lại.
- **Cách sửa:** Luôn xóa `build/` khi chép sang thư mục mới hoặc thử phá trực tiếp trên nhánh nháp rồi hoàn tác sạch bằng `Discard changes` trên GitHub Desktop.
- **Test chặn lỗi quay lại:** Kiểm tra lại cả 5 lỗi giả của 5 thành viên đều báo `Failed > 0`; `git status` sạch trước khi commit.
- **Xác nhận:** Đã tự kiểm chứng ngày 22/12/2026 trên nhánh D5 của An (`test_d5_an` bắt lỗi ngay khi dịch lại đúng thư mục).

## D06 – Đối chứng chưa công bằng trong bench YCĐX4

- **Hiện tượng:** Bản đo cũ cho thấy 2 mảng sắp sẵn nhanh hơn `PrefixTrie` nhiều lần một cách bất thường.
- **Tái hiện:** So mã `bench_trie.cpp` bản cũ: phía mảng chỉ tìm trên mã môn bằng `"cs001"` và dừng ở 10 kết quả đầu, không chuẩn hóa chuỗi truy vấn và không khử trùng giữa mã với tên.
- **Nguyên nhân:** Hai bên không thực hiện cùng khối lượng công việc và dữ liệu cũ đều bắt đầu bằng `"CS"` nên tiền tố `"c"` khớp toàn bộ.
- **Cách sửa:** Sinh danh mục từ 24 từ tiếng Việt có dấu kết hợp 8 đầu mã môn; phía 2 mảng sắp cũng chuẩn hóa truy vấn, tìm nhị phân trên cả mảng mã lẫn mảng tên và trừ phần giao như `suggestCourses`.
- **Test chặn lỗi quay lại:** `bench_runner --trie` đối chiếu tổng số môn khớp giữa `Trie` và `2 mảng sắp`, in `Prefix count correctness: PASS`.
- **Xác nhận:** Đã chạy lại `bench_runner --trie` ngày 22/12/2026 ở mốc 10.000 và 100.000 học phần, kết quả in `PASS` ở mọi độ dài tiền tố.

## D05 – Lệch số môn khớp khi cắt tiền tố trúng dấu cách cuối

- **Hiện tượng:** Khi cắt ngẫu nhiên `len` ký tự đầu của tên môn để đo benchmark, có truy vấn báo tổng số môn khớp của cách đối chứng lệch so với `suggestCourses`.
- **Tái hiện:** Cắt `src.substr(0, len)` ngay vị trí kết thúc bằng dấu cách (ví dụ `"cau "`) rồi truyền thẳng vào hàm đối chứng không qua `normalizeSearch`.
- **Nguyên nhân:** `suggestCourses` luôn gọi `normalizeSearch` cắt bỏ dấu cách cuối thành `"cau"`, còn hàm đối chứng giữ nguyên `"cau "` nên khớp ít hơn.
- **Cách sửa:** Chuẩn hóa tiền tố bằng `normalizeSearch` trước khi đưa vào cả 3 phương pháp đo trong `bench/bench_trie.cpp`.
- **Test chặn lỗi quay lại:** Cả hai mốc 10.000 và 100.000 học phần đều đạt `Prefix count correctness: PASS`.
- **Xác nhận:** Đã tự kiểm tra lại trong `bench/bench_trie.cpp` ngày 22/12/2026, không còn trường hợp lệch kết quả.

## D01 – Khoảng trắng không ngắt U+00A0 làm tìm kiếm tiếng Việt không khớp

- **Hiện tượng:** Gõ `"cau truc"` không tìm ra môn `"Cấu trúc"` nếu tên môn được sao chép từ trang web hoặc file Word có chứa khoảng trắng không ngắt `U+00A0`.
- **Tái hiện:** Gọi `normalizeSearch("Cấu\xC2\xA0trúc")` khi chưa xử lý `0xC2 0xA0`, chuỗi trả về vẫn còn 2 byte `C2 A0` dính giữa hai từ thay vì dấu cách ASCII `' '`.
- **Nguyên nhân:** `isSpace` chỉ kiểm các ký tự trắng ASCII (`' '`, `'\t'`, `'\r'`, `'\n'`), bỏ sót cặp byte UTF-8 `0xC2 0xA0` của `U+00A0`.
- **Cách sửa:** Nhận diện thêm cặp byte `0xC2 0xA0` là khoảng trắng trong `src/core/TextNormalizer.cpp` và nhảy chỉ số `i += 2`.
- **Test chặn lỗi quay lại:** `testNormalizeWhitespaceAndBrokenInput` trong `tests/test_d5_an.cpp` (đổi `bool nbsp = false;` báo `Failed: 2`, khôi phục lại báo `Failed: 0`).
- **Xác nhận:** Đã tự thử phá dòng `nbsp` và chạy lại `test_d5_an` ngày 22/12/2026 (`Passed assertions: 85, Failed: 2` khi phá; `Passed assertions: 87, Failed: 0` sau khi khôi phục).
