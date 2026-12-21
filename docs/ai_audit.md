# Nhật ký kiểm soát hỗ trợ AI (AI Audit Log) - Nhóm 3

Tài liệu ghi nhận phạm vi hỗ trợ của công cụ AI trong giai đoạn triển khai **D4** (C++17, CMake) theo đúng thiết kế D2 và D3.

| Giai đoạn | Phạm vi hỗ trợ | Kiểm chứng bởi thành viên |
| :--- | :--- | :--- |
| Khung dự án & CMake | Khởi tạo `CMakeLists.txt`, CI workflow và quy tắc format | Biên dịch sạch không cảnh báo ở chế độ Release |
| CTDL & Giải thuật tự cài | Rà soát cài đặt `HashTable`, `Waitlist`, `Trie`, `Algorithms` (không dùng STL map/unordered_map/sort ở lõi) | Kiểm thử bất biến `wlCheck`, `WL03`, `MS1–MS4` |
| Nghiệp vụ MC1, MC2, YCĐX1–YCĐX5 | Đối chiếu thứ tự kiểm tra lỗi `Output 1–11`, `RB1–RB10`, `EC01–EC35` | Pass toàn bộ 6 bộ unit test CTest và CLI smoke test |
| Tầng Persistence & Benchmark | Kiểm tra nạp/lưu 5 tệp CSV (`EC03`, `EC29`, `EC30`, `EC32`) và khung đo 10K / 100K | Chạy thực nghiệm và kiểm chứng trực tiếp trên máy |
