# Nhật ký debug – Nguyễn Văn Thiện Quý

Mục mới nhất ở trên. Các mục D01–D12 được phát hiện khi chuẩn bị D5 với sự hỗ trợ của AI (Claude). Người phụ trách tự tái hiện lại rồi điền dòng "Xác nhận".

## [Cần bổ sung] Mục do chính bạn phát hiện

- **Hiện tượng:**
- **Tái hiện:**
- **Nguyên nhân:**
- **Cách sửa (commit):**
- **Test chặn lỗi quay lại:**

## D12 – Thử phá cho kết quả giả (quy trình)

- **Hiện tượng:** Lần thử phá đầu tiên báo cả 7 lỗi giả đều lọt qua.
- **Tái hiện:** Chép repo kèm thư mục build cũ sang thư mục khác rồi cài lỗi.
- **Nguyên nhân:** CMakeCache trong build cũ trỏ về mã nguồn gốc, nên lỗi giả không được biên dịch.
- **Cách sửa:** Luôn xóa build và cấu hình lại trong bản sao; chỉ chạy thử phá trên bản sao, không trên thư mục làm việc.
- **Test chặn lỗi quay lại:** Chạy lại: 7/7 lỗi giả bị bắt; git diff sạch trước khi commit.
- **Xác nhận:** [Cần bổ sung: ngày tự tái hiện, commit]

## D09 – Bench MC1 – quét tăng mạnh (đọc kết quả đo)

- **Hiện tượng:** N tăng 10 lần (10K lên 100K) nhưng quét tuần tự tăng khoảng 44 lần; riêng 10K lên 30K (N gấp 3) đã tăng 12 lần.
- **Tái hiện:** Đo quét hết mảng lớp ở 10K, 20K, 30K, 50K, 70K, 100K.
- **Nguyên nhân:** Mỗi ClassSection 264 byte. Từ 20K lên 30K lớp (5,3 lên 7,9 MB), chi phí mỗi phần tử tăng từ 1,04 lên 4,86 ns: dữ liệu vượt cache L2 4 MB.
- **Cách sửa:** Thêm mốc 30K vào bench_mc1 để thấy bước nhảy; ghi giải thích vào báo cáo.
- **Test chặn lỗi quay lại:** Lặp lại được bằng bench_runner --mc1.
- **Xác nhận:** [Cần bổ sung: ngày tự tái hiện, commit]

## D03 – Test bị crash thay vì báo lỗi (thử phá M3)

- **Hiện tượng:** Cài lỗi coi hai lớp nối tiếp là trùng lịch làm test_register_yc5 bị Segmentation fault.
- **Tái hiện:** Đổi < thành <= trong Schedule::overlaps (Models.h) rồi chạy test_register_yc5.
- **Nguyên nhân:** Test đọc suggestions[0] khi danh sách gợi ý rỗng (3 chỗ trong 2 tệp).
- **Cách sửa:** Chỉ đọc phần tử đầu khi danh sách không rỗng (test_register_yc5 ×2, test_hashtable_mc1_yc1 ×1).
- **Test chặn lỗi quay lại:** Lỗi giả M3 giờ cho kết quả Failed, chương trình chạy hết.
- **Xác nhận:** [Cần bổ sung: ngày tự tái hiện, commit]
