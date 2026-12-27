# Lời nói gợi ý (khoảng 10 phút)

1. **Bìa (20 giây).** Em chào thầy và các bạn. Nhóm 204 trình bày chủ đề 7, tìm kiếm mẫu trong văn bản lớn, cùng bài chung là tích vô hướng.
2. **Hai bài toán (40 giây).** Tích vô hướng dễ chia việc, khó ở chỗ cộng dồn. Tìm mẫu thì khó ở hai chỗ: mẫu bị cắt ở ranh giới khối, và tệp lớn đọc lâu.
3. **Tích vô hướng (1 phút).** Speedup không chỉ phụ thuộc số luồng. Khi hai vector vừa cache L3 thì 4 luồng nhanh hơn 2,67 lần. Khi vượt cache, các nhân cùng chờ RAM nên chỉ được khoảng 1,2 lần. Bản atomic từng phần tử cho kết quả đúng nhưng chậm hơn cả tuần tự.
4. **Thuật toán (50 giây).** KMP cho một mẫu, Aho-Corasick cho nhiều mẫu trong một lượt quét. Cả hai đều quét tuần tự, nên không thể cắt văn bản ra rồi chạy ngay.
5. **PCAM (40 giây).** Chia theo văn bản, vì Aho-Corasick đã xử lý mọi mẫu trong một lượt. Truyền thông gồm phần gối đầu và bước gom kết quả.
6. **Ranh giới (1 phút 20).** Đây là ý chính. Mỗi luồng khởi động sớm m_max trừ 1 byte, nhưng chỉ ghi lần khớp có byte cuối nằm trong khối của mình. Mẫu màu cam kết thúc ở khối c nên chỉ luồng 2 ghi. Không sót vì phần gối đầu đủ dài để thấy trọn mẫu. Không trùng vì mỗi byte cuối thuộc đúng một khối.
7. **Gom kết quả (40 giây).** Prefix sum cho biết mỗi khối ghi vào đâu, nên các luồng chép cùng lúc mà không cần khóa.
8. **Kiểm thử (50 giây).** So từng vị trí với bản vét cạn. Nhóm còn cố ý phá mã để chắc rằng bộ kiểm thử bắt được lỗi.
9. **Cách đo (40 giây).** Lần đo đầu bị nhiễu do tải nền nên nhóm bỏ, đổi sang chạy theo vòng với thứ tự ngẫu nhiên rồi đo lại.
10. **Speedup (50 giây).** Riêng phần tìm đạt 3,68 lần trên 4 nhân. Tính cả đọc tệp thì còn 2,60. Từ 4 lên 8 luồng là siêu phân luồng nên lợi ít hơn.
11. **Amdahl (50 giây).** 16,5% thời gian không song song được. Công thức dự đoán 2,67 với 4 luồng, đo được 2,60.
12. **Cách đọc tệp (1 phút).** Khi đọc thẳng từ đĩa, hai bộ đệm giảm 23% thời gian so với đọc theo khối thường, và chỉ tốn 43 MB RAM thay vì hơn 1 GB.
13. **Số mẫu, dữ liệu lệch (50 giây).** Nhiều mẫu thì bảng vượt cache nên chậm lại. Dữ liệu lệch thì cần chia nhỏ khối; static xoay vòng và dynamic gần như nhau.
14. **Kết luận (30 giây).** Nêu ba ý trên slide và nói thẳng hạn chế.

## Demo ngắn (nếu thầy yêu cầu)
```powershell
.\build.ps1 -Test
.\build\search --file tests/data/mau.txt --patterns tests/data/mau_patterns.txt --threads 4 --reps 1 --out build/kq.txt
Get-Content build/kq.txt -Encoding utf8
.\build\search --file data/t256.txt --patterns data/p100.txt --threads 0 --reps 3
.\build\search --file data/t256.txt --patterns data/p100.txt --threads 4 --reps 3
```
Câu hỏi thường gặp: mục 4 của `docs/giai_thich.md`.

---
*Lời nói được soạn với sự hỗ trợ của AI (Claude Code), xem `AI_USAGE.md`.*
