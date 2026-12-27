# Giải thích thiết kế và mã nguồn

## 1. Tích vô hướng (`src/dot/dot.cpp`)
| Hàm | Ý tưởng | Điều cần rút ra |
|---|---|---|
| `dot_seq` | vòng lặp thường | mốc tính speedup |
| `dot_seq_simd` | cho phép dùng AVX, 4 `double` một lệnh | song song ở mức lệnh |
| `dot_reduction` | mỗi luồng một `s` riêng, cộng lại ở cuối | cách nên dùng |
| `dot_critical` | tự viết lại reduction, vào `critical` một lần mỗi luồng | tương đương reduction |
| `dot_atomic` | `atomic` ở từng phần tử | đúng nhưng chậm vì các luồng phải xếp hàng |
| `dot_false_sharing` | mỗi luồng một ô, các ô kề nhau | chậm vì chung cache line |
| `dot_padded` | như trên nhưng cách nhau 128 byte | bỏ được false sharing |

- Nếu bỏ `reduction`, nhiều luồng cùng đọc-sửa-ghi `s`: đó là race condition, kết quả sai và thay đổi mỗi lần chạy.
- `volatile` trong `dot_slots` buộc ghi ra bộ nhớ ở mỗi vòng. Không có nó, trình biên dịch giữ tổng trong thanh ghi và không còn thấy false sharing.
- Cộng số thực không có tính kết hợp, nên bản song song có thể lệch ở các chữ số cuối so với bản tuần tự.
- Vector lớn không nằm trong cache: các luồng cùng chờ RAM, nên speedup bị chặn bởi băng thông bộ nhớ chứ không phải bởi số nhân.

## 2. Tìm mẫu theo PCAM
| Bước | Lựa chọn |
|---|---|
| **P**artitioning | phân rã theo dữ liệu: chia văn bản thành các khối liên tiếp |
| **C**ommunication | mỗi khối đọc thêm tối đa `m_max - 1` byte bên trái; cuối cùng gom kết quả bằng prefix sum |
| **A**gglomeration | cỡ khối đủ lớn để phần gối đầu và chi phí lập lịch không đáng kể |
| **M**apping | `static` khi tải đều; `dynamic` khi mật độ khớp lệch giữa các vùng |

### KMP (`kmp.hpp`)
`fail_[i]` là độ dài tiền tố thực sự dài nhất của `p[0..i]` cũng là hậu tố của nó. Khi lệch ký tự, `k` lùi về `fail_[k-1]`, con trỏ văn bản không lùi. Mỗi bước `k` tăng tối đa 1 nên tổng số lần lùi không quá `n`: tổng cộng O(n + m).

### Aho-Corasick (`aho_corasick.hpp`)
1. Dựng trie của các mẫu.
2. BFS tính `fail` (hậu tố dài nhất cũng là nút của trie), điền kín bảng `next_[trạng thái][byte]`.
3. Bit cao nhất của mỗi mục chuyển cho biết trạng thái đích có khớp hay không, nhờ vậy đa số byte chỉ cần một lần tra bảng.

Mỗi byte một phép chuyển, không phụ thuộc số mẫu về mặt lý thuyết: O(n + số lần khớp). Thực tế bảng tốn 1 KB mỗi trạng thái, nhiều mẫu thì vượt cache và chậm đi.

### Vì sao không sót và không trùng
Gọi khối là `[b, e)`. Luồng quét từ `b - (m_max - 1)` và chỉ ghi nhận lần khớp có byte cuối `i` với `b <= i < e`.
- **Không sót:** lần khớp dài `m <= m_max` kết thúc tại `i >= b` bắt đầu tại `i - m + 1 >= b - (m_max - 1)`, tức nằm trọn trong vùng quét. Nếu vùng quét chạm đầu tệp thì hiển nhiên đúng.
- **Không trùng:** các khối rời nhau và phủ kín tệp, nên mỗi byte cuối thuộc đúng một khối.

Với một mẫu duy nhất, điều kiện `i >= own` luôn đúng vì gối đầu `m - 1` byte chưa đủ cho một lần khớp trọn. Nó cần thiết khi có mẫu ngắn hơn `m_max`.

### Gom kết quả (`parallel.hpp`)
Mỗi khối có vector riêng. `offset[c+1] = offset[c] + part[c].size()` cho biết khối `c` ghi vào đâu, nên các luồng chép đồng thời mà không đụng nhau, và thứ tự vẫn như bản tuần tự dù lịch là `dynamic`. Bản `critical` dùng chung một vector nên phải xếp hàng và sắp xếp lại.

### Ba cách đọc tệp (`file_io.hpp`)
- `whole`: đọc hết rồi tìm. Đơn giản, tốn RAM bằng cỡ tệp.
- `block`: đọc từng khối, giữ lại `m_max - 1` byte cuối của khối trước. RAM không phụ thuộc cỡ tệp.
- `double`: hai bộ đệm; một luồng đọc khối sau trong khi các luồng khác tìm ở khối trước. Có lợi khi thời gian đọc đáng kể so với thời gian tìm.

`--direct 1` bỏ qua page cache của Windows để đo tốc độ đĩa thật. Địa chỉ và số byte đọc phải là bội của 4096.

## 3. Rà soát lỗi song song
| Biến chia sẻ | Ai ghi | Vì sao an toàn |
|---|---|---|
| `buf`, automat | không ai ghi khi đang tìm | chỉ đọc |
| `part[c]` | đúng luồng xử lý khối `c` | mỗi phần tử một luồng ghi |
| `out` khi gom | luồng `c` ghi `[offset[c], offset[c+1])` | các đoạn rời nhau |
| `shared` (bản critical) | mọi luồng | nằm trong `critical` |
| hai bộ đệm | luồng đọc ghi từ `pad` trở đi ở bộ đệm kia | phần đuôi được chép xong trước khi luồng đọc chạy; `next.get()` là điểm đồng bộ |

- **Deadlock:** mỗi chỗ chỉ dùng một `critical`, không lồng khóa.
- **Rò rỉ tài nguyên:** bộ nhớ và tệp được giải phóng trong hàm hủy (`unique_ptr`, `vector`, `FileReader`).
- **Giới hạn:** GCC trên Windows không có ThreadSanitizer. Bù lại, bộ test so kết quả với bản vét cạn ở nhiều số luồng, cỡ khối, lịch chạy, và lặp 500 lần với `dynamic`.

## 4. Câu hỏi thường gặp khi vấn đáp
1. **Vì sao speedup không đạt 8 với 8 luồng?** Máy có 4 nhân vật lý; hai luồng trên một nhân dùng chung đơn vị tính toán và cache. Ngoài ra còn phần tuần tự (Amdahl) và băng thông RAM.
2. **Efficiency tính thế nào?** `E = S / p`, với `S = T_tuần_tự / T_p`. Mốc là chương trình tuần tự thật, không phải bản song song chạy một luồng.
3. **Vì sao báo cáo median?** Ít bị ảnh hưởng bởi lần chạy bị hệ điều hành chen ngang; kèm min, max, IQR để thấy độ phân tán.
4. **Nếu gối đầu dài hơn `m_max - 1`?** Vẫn đúng, chỉ quét thừa.
5. **Khi nào `dynamic` tốt hơn `static`?** Khi thời gian xử lý các khối khác nhau nhiều.
6. **Vì sao không dùng `critical` cho mỗi kết quả?** Các luồng phải xếp hàng; càng nhiều lần khớp càng chậm.

---
*Tài liệu được soạn với sự hỗ trợ của AI (Claude Code), xem `AI_USAGE.md`.*
