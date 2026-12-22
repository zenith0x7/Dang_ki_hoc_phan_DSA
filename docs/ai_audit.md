# Nhật ký sử dụng AI (AI Audit) - Nhóm 3

Công cụ: Claude (Anthropic). Mỗi dòng ghi AI đã làm gì, nhóm kiểm chứng bằng cách nào và ai chịu trách nhiệm.

## D4 – Cài đặt

| Phần | AI đã làm | Kiểm chứng | Người chịu trách nhiệm |
| :--- | :--- | :--- | :--- |
| Toàn bộ mã nguồn D4 | Sinh mã theo đặc tả D2/D3 (CMake, CI, HashTable, Waitlist, Trie, Algorithms, nghiệp vụ MC1, MC2, YCĐX1–5, CSV, CLI, test, benchmark). Nhóm chia sở hữu theo tệp; từng người commit phần mình lên GitHub (20–22/12/2026). | Build Release không cảnh báo; 6 bộ test và smoke test CLI đạt | Chủ sở hữu từng tệp theo bảng phân công |
| Web `frontend/` | Sinh giao diện 2 vai trò gọi `registration_cli --json` | Chạy thử thủ công | Vinh |

## D5 – Kiểm thử, debug, hiệu năng

| Phần | AI đã làm | Kiểm chứng | Người chịu trách nhiệm |
| :--- | :--- | :--- | :--- |
| `tests/test_d5_*.cpp`, thêm nhãn EC và chặn đọc danh sách rỗng ở test cũ | Viết test; kỳ vọng dựa trên D2/D3 và hành vi code | 11/11 bộ test đạt, sạch dưới ASan/UBSan; cài 7 lỗi giả, test bắt cả 7 | Mỗi người với tệp của mình |
| Sửa `normalizeSearch` nhận U+00A0 là khoảng trắng | Phát hiện qua test mới và sửa | Test đỏ trước khi sửa, xanh sau khi sửa (nhật ký D01) | An |
| 5 tệp `bench/*.cpp`, `bench_data_gen.h`, `run_all.sh`, `median.py`, `check_layers.sh`, CI sanitizer | Viết và sửa để đối chứng làm cùng việc (nhật ký D04–D11) | `run_all.sh` chạy 5 lượt, mọi phép đo `check=OK` | An (đo chính thức), mỗi người với bench của mình |
| `docs/test_matrix.md`, `docs/debug/*.md`, báo cáo D5 | Soạn bản thảo | Từng người đọc và tự tái hiện các mục mang tên mình | Uyên (bảng phủ), mỗi người (nhật ký) |

## Xác nhận của từng thành viên

| Thành viên | Đã đọc hiểu (hàm, tệp) | Đã tự sửa hoặc viết thêm | Giải thích được khi không có AI |
| :--- | :--- | :--- | :--- |
| Nguyễn Văn Thiện Quý | [Cần bổ sung] | [Cần bổ sung] | [Cần bổ sung] |
| Lê Hoàng Vinh | [Cần bổ sung] | [Cần bổ sung] | [Cần bổ sung] |
| Nguyễn Vũ Phương Uyên | [Cần bổ sung] | [Cần bổ sung] | [Cần bổ sung] |
| Phan Võ Thanh An | [Cần bổ sung] | [Cần bổ sung] | [Cần bổ sung] |
| Trần Văn Tú | [Cần bổ sung] | [Cần bổ sung] | [Cần bổ sung] |
