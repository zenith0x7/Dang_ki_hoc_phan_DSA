# Nhật ký debug – Phan Võ Thanh An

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

## D06 – Bench YCĐX4 – đối chứng (rà soát bench)

- **Hiện tượng:** Bench cũ cho thấy 2 mảng sắp nhanh hơn Trie 5–9 lần.
- **Tái hiện:** So mã bench cũ: phía mảng chỉ đếm tổng; một phép đo còn chỉ tìm theo mã, dừng ở 10 kết quả.
- **Nguyên nhân:** Đối chứng không làm cùng việc: không chuẩn hóa truy vấn, không dựng K kết quả; dữ liệu suy biến (mọi mã bắt đầu bằng CS nên "c" khớp 100%).
- **Cách sửa:** Đối chứng làm đủ việc; danh mục 40 từ tiếng Việt có dấu, 8 tiền tố mã; 1.000 truy vấn mỗi độ dài 1/3/5/10.
- **Test chặn lỗi quay lại:** check=OK so tổng số khớp của Trie, 2 mảng sắp và quét thô.
- **Xác nhận:** [Cần bổ sung: ngày tự tái hiện, commit]

## D05 – Bench YCĐX4 – lệch kết quả (đọc kết quả đo)

- **Hiện tượng:** Bench báo MISMATCH ở tiền tố dài 10 ký tự.
- **Tái hiện:** bench_runner --trie, dòng len=10.
- **Nguyên nhân:** Tiền tố cắt từ tên có thể kết thúc bằng dấu cách; suggestCourses cắt bỏ, cách đối chứng thì không.
- **Cách sửa:** Chuẩn hóa tiền tố một lần trước khi đưa cho cả 3 cách.
- **Test chặn lỗi quay lại:** check=OK ở mọi độ dài tiền tố.
- **Xác nhận:** [Cần bổ sung: ngày tự tái hiện, commit]

## D01 – TextNormalizer – khoảng trắng không ngắt (test mới)

- **Hiện tượng:** Tìm "cau truc" không ra môn có tên "Cấu trúc" khi tên được dán từ web/Word.
- **Tái hiện:** normalizeSearch("Cấu\u00A0trúc") trả về chuỗi còn 2 byte C2 A0 thay vì "cau truc".
- **Nguyên nhân:** Hàm chỉ coi khoảng trắng ASCII là khoảng trắng; U+00A0 bị giữ như ký tự thường.
- **Cách sửa:** Nhận thêm cặp byte C2 A0 là khoảng trắng trong normalizeSearch.
- **Test chặn lỗi quay lại:** testNormalizeWhitespaceAndBrokenInput (test_d5_an): 2 phép kiểm đỏ trước khi sửa, xanh sau khi sửa.
- **Xác nhận:** [Cần bổ sung: ngày tự tái hiện, commit]
