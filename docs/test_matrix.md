# Bảng phủ yêu cầu và ca biên → Bộ test tự động (D5)

- Chạy toàn bộ 11 bộ test: `ctest --test-dir build --output-on-failure`
- Chạy kiểm tra giao diện dòng lệnh (14 lệnh): `bash tests/cli_smoke.sh build/registration_cli`
- Chạy kiểm tra tách kiến trúc 3 tầng: `bash scripts/check_layers.sh`

## 1. Trường hợp biên EC01–EC35 (đối chiếu D2 & D3)

| Mã biên | Nội dung kiểm tra | Bộ test nền D4 (tệp :: hàm) | Bộ test bổ sung D5 (tệp :: hàm) |
| :--- | :--- | :--- | :--- |
| `EC01, EC02` | Mã rỗng, thừa khoảng trắng đầu/cuối/giữa, chữ hoa/thường | `test_hashtable_mc1_yc1 :: testMC1LookupAndEdgeCases` | `test_d5_quy :: testTransferAndRegisterInputErrors` |
| `EC03` | Dòng CSV lỗi định dạng, tên học phần rỗng | `test_csv :: testConfigNegativeAbortEC03, testEC03EC29EC30EC32AndRoundTrip` | `test_d5_tu :: testRoundTripSpecialCharacters` |
| `EC04–EC07, EC09, EC11, EC22` | Suất cuối, lớp đầy, sĩ số 0, trần tín chỉ, đăng ký trùng, hủy 2 lần | `test_register_yc5 :: testRegisterCoreEdgeCases` | `test_d5_quy :: testTransferAndRegisterInputErrors, testTransferPromotesWaitlistAndSameClass` |
| `EC08` | Hai ca học nối tiếp (`end_1 == start_2`) và giao nhau 1 phút | `test_register_yc5 :: testRegisterCoreEdgeCases` | `test_d5_uyen :: testModelBoundaries`; `test_d5_quy :: testTransferPromotesWaitlistAndSameClass` |
| `EC10, EC15, EC16` | Rút chờ đăng ký lại xuống cuối hàng; rút đầu/giữa/cuối; `NOT_WAITLISTED` | `test_mc2b_yc3 :: testYCDX3RankWithdrawAndGlobalSeqGap` | `test_d5_uyen :: testWaitlistEdges, testRejoinGoesToTailAndIndependentWaitlists` |
| `EC12–EC14` | Hủy khi hàng chờ rỗng; loại ứng viên không hợp lệ đôn người kế; đồng thời điểm theo `seq_no` | `test_mc2b_yc3 :: testMC2bAutoEvictAndSameTimestamp` | `test_d5_uyen :: testSkipInvalidCandidateAndPromoteNext` |
| `EC17, EC-MC2a.1–6` | Tham số lọc sai, khoảng 1 điểm tín chỉ, rỗng, hòa chỗ trống, lớp đầy, lớp mới mở | `test_mc2a_yc2 :: testMC2aFilterClasses` | `test_d5_vinh :: testFilterAgainstBruteForce, testSingleCreditDeptAndWaitlistNoConflict` |
| `EC18, EC26, EC28` | Chuyển lớp nguyên tử, thất bại giữ chỗ cũ, đôn hàng chờ lớp cũ | `test_hashtable_mc1_yc1 :: testYCDX1TransferAtomicAndEdgeCases` | `test_d5_quy :: testTransferAndRegisterInputErrors, testTransferPromotesWaitlistAndSameClass` |
| `EC19` | Mọi lớp thay thế cùng môn đều đầy hoặc trùng lịch; bỏ lịch lớp nguồn khi đổi ca | `test_mc2a_yc2 :: testYCDX2SuggestAlternatives` | `test_d5_vinh :: testSuggestAllFullEC19, testSingleCreditDeptAndWaitlistNoConflict` |
| `EC20, EC21` | Mở thêm lớp theo ngưỡng `k`, trần `n`; tăng sĩ số tự đôn hàng chờ | `test_register_yc5 :: testRegisterCoreEdgeCases` | `test_d5_tu :: testSpecialEnrollAndAdminErrors` |
| `EC23–EC27` | Đặc cách vào lớp đầy, tự gỡ hàng chờ, chặn trùng môn/trùng giờ, cho phép vượt trần TC | `test_register_yc5 :: testYCDX5SpecialEnrollAllEdgeCases` | `test_d5_tu :: testSpecialEnrollAndAdminErrors, testBlankReasonAndWaitlistOrderRoundTrip` |
| `EC28` | Lớp đang vượt sĩ số do đặc cách có người hủy thì chưa đôn chờ; `availableSlots() == 0` | `test_register_yc5 :: testYCDX5SpecialEnrollAllEdgeCases` | `test_d5_uyen :: testModelBoundaries` |
| `EC29, EC30, EC32` | Vượt sĩ số khi nạp CSV, khôi phục `next_seq_no`, tính lại toàn bộ bộ đếm | `test_csv :: testEC03EC29EC30EC32AndRoundTrip` | `test_d5_tu :: testRoundTripSpecialCharacters, testBlankReasonAndWaitlistOrderRoundTrip` |
| `EC31` | Toàn bộ ứng viên trong hàng chờ đều không còn hợp lệ khi đôn | `test_mc2b_yc3 :: testEC31AllCandidatesInvalid` | `test_d5_uyen :: testSkipInvalidCandidateAndPromoteNext` |
| `EC33, EC34` | Biên độ dài tiền tố 50/51, giới hạn `K`, truy vấn chữ hoa/có dấu/NFD = không dấu | `test_yc4 :: testYCDX4PrefixAutocompleteAndEC33toEC35` | `test_d5_an :: testEC33Boundaries, testUppercaseAccentedAndLimitOne` |
| `EC35` | Ưu tiên nhóm khớp mã trước khớp tên, không đếm trùng môn khớp cả hai, đếm đúng `remaining` | `test_yc4 :: testYCDX4PrefixAutocompleteAndEC33toEC35` | `test_d5_an :: testEC35GroupAFillsLimit, testYCDX4DifferentialRandom, testUppercaseAccentedAndLimitOne` |

## 2. Ràng buộc toàn cục RB1–RB10

| Ràng buộc | Nội dung | Được kiểm chứng qua |
| :--- | :--- | :--- |
| `RB1` | Mã định danh duy nhất sau chuẩn hóa | `EC01`, `EC02`, `EC03` |
| `RB2` | Không vượt sĩ số lớp (trừ ghi danh đặc cách PĐT) | `EC04–EC06`, `EC21`, `EC28`, `EC29` |
| `RB3` | Không học hai lớp của cùng một học phần | `EC09`, `EC25` |
| `RB4` | Không giao khung giờ giữa các lớp đang `ENROLLED` | `EC08`, `EC19`, `EC27` |
| `RB5` | Tổng tín chỉ không vượt `max_credits` (trừ đặc cách) | `EC07`, `EC26` |
| `RB6` | Mỗi cặp sinh viên – lớp chỉ ở một trạng thái duy nhất | `EC09`, `EC11`, `EC16` |
| `RB7` | `seq_no` hàng chờ tăng nghiêm ngặt toàn cục | `EC10`, `EC14`, `EC30` |
| `RB8` | Kiểm tra lại đầy đủ `RB2–RB5` tại thời điểm đôn hàng chờ | `EC13`, `EC31` |
| `RB9` | Mở lớp bổ sung tuân thủ ngưỡng `k` và trần `n` | `EC20` |
| `RB10` | Thao tác chuyển lớp nguyên tử; lưu/nạp CSV bảo toàn trạng thái | `EC18`, `EC29`, `EC30`, `EC32` |

## 3. Cấu trúc dữ liệu tự cài đặt và giải thuật cốt lõi

| Thành phần | Các tính chất được kiểm thử | Tệp và hàm kiểm thử |
| :--- | :--- | :--- |
| `HashTable<V>` | Xử lý va chạm dây chuyền FNV-1a, ghi đè cùng khóa, xóa giữa chuỗi, chèn lại, rehash đúng ngưỡng `0,75`, `clear()`, `100.000` khóa, generic `HashTable<string>` | `test_hashtable_mc1_yc1 :: testHashTableOperations`; `test_d5_quy :: testHashTableCollisionAndReinsert, testHashTableRehashThresholdAndClear` |
| `Waitlist` (Pool DLL + Hash) | Đối chiếu `WL03` với `vector` (3 kịch bản × 1.500 bước), `wlCheck()` sau mỗi bước, rút đầu/giữa/cuối $O(1)$, tái sử dụng ô nhớ trong pool | `test_mc2b_yc3 :: testWaitlistWL03Differential`; `test_d5_uyen :: testWL03ManySeeds, testWaitlistEdges` |
| `mergeSort` & `lowerBound`/`upperBound` | Phân bố `MS1–MS4`, giữ tính ổn định khi khóa trùng dày, biên mảng rỗng/1 phần tử, generic `vector<string>`, đối chiếu `std::stable_sort` và `std::lower_bound`/`upper_bound` | `test_mc2a_yc2 :: testMergeSortMS1toMS4, testBinarySearchBounds`; `test_d5_vinh :: testStabilityAndSmallInputs, testRandomAgainstStdAndBounds` |
| `PrefixTrie` & `TextNormalizer` | Đủ 134 chữ cái tiếng Việt có dấu (NFC & NFD), khoảng trắng `U+00A0`, BOM, UTF-8 cắt dở, `subtree_count` không đếm lặp, thứ tự thu thập, bảng loại trừ, cập nhật động khi thêm môn/mở lớp | `test_yc4 :: testVietnameseNormalizationNFCAndNFD`; `test_d5_an :: testEveryVietnameseLetterNFCAndNFD, testNormalizeWhitespaceAndBrokenInput, testPrefixTrieInvariants, testTrieRandomCountAgainstScan` |
| `CsvStore` & Tách 3 tầng | Lưu rồi nạp lại đủ 5 thực thể, dấu phẩy/ngoặc kép, BOM/CRLF, bỏ qua dòng hỏng, thiếu tệp, kiểm tra tự động ranh giới 3 tầng | `test_csv`; `test_d5_tu :: testRoundTripSpecialCharacters, testBlankReasonAndWaitlistOrderRoundTrip`; `scripts/check_layers.sh`; `tests/cli_smoke.sh` |
