# Kết quả benchmark trên máy Phong

**Thành viên:** Đinh Hải Phong

## 1. Cấu hình máy và phương pháp đo

| Thông số | Máy Phong | Máy Minh |
|---|---|---|
| CPU | Intel Core i5-12600K | Intel Core i7-3770K |
| Nhân vật lý / luồng logic | 10 / 16 | 4 / 8 |
| RAM | 32 GB, 3200 MHz | 12 GB, 1600 MHz |
| Bộ nhớ đệm L3 | 20 MB | 8 MB |
| Hệ điều hành | Windows 10 Pro | Windows 10 Home |
| GCC | 15.3.0 (WinLibs UCRT POSIX) | 16.2.0 |
| Chế độ nguồn | High performance | High performance |
| Số lần đo mỗi cấu hình | 5 | 7 |

Máy Phong biên dịch bằng C++17 với các cờ `-O3 -march=native -fopenmp -static`.
Hai bài kiểm thử DOT và Search trên máy Phong đều không phát hiện lỗi.

Số liệu lấy từ `dot_raw.csv` và `search_raw.csv` của hai máy. So sánh các cấu hình chung với 1, 2, 3, 4, 6 và 8 luồng, lấy trung vị thời gian thực thi của từng cấu hình. Speedup được tính bằng thời gian 1 luồng chia cho thời gian p luồng của cùng máy. Thời gian trong bảng được quy đổi sang mili giây (ms); càng thấp càng tốt.

## 2. Kết quả DOT

Tích vô hướng với 50 triệu phần tử, sử dụng biến thể `reduction`. Chỉ xét thời gian tính toán `time_s`, không bao gồm khởi tạo dữ liệu.

| Số luồng | Phong (ms) | Minh (ms) | Speedup Phong | Speedup Minh |
|---:|---:|---:|---:|---:|
| 1 | 30,882 | 59,371 | 1,00 | 1,00 |
| 2 | 22,139 | 48,441 | 1,39 | 1,23 |
| 3 | 21,510 | 48,023 | 1,44 | 1,24 |
| 4 | 19,550 | 48,516 | 1,58 | 1,22 |
| 6 | 20,021 | 47,348 | 1,54 | 1,25 |
| 8 | 19,515 | 48,449 | 1,58 | 1,23 |

![So sánh thời gian DOT giữa máy Phong và máy Minh](figures/dot_comparison.png)

**Nhận xét:** Trên máy Phong, tăng từ 1 lên 8 luồng làm thời gian giảm từ 30,882 ms xuống 19,515 ms, tương ứng speedup 1,58 lần. Hiệu năng gần như bão hòa từ 4 luồng. Máy Minh đạt speedup 1,23 lần tại 8 luồng và thời gian thấp nhất trong các cấu hình đã đo là ở 6 luồng (47,348 ms). Tại 8 luồng, thời gian của máy Minh gấp 2,48 lần máy Phong. Giới hạn băng thông bộ nhớ và chi phí song song có thể góp phần làm DOT không tăng tốc tuyến tính.

## 3. Kết quả KMP

Tìm một mẫu trong tệp `data/t256.txt` (256 MiB = 268.435.456 byte), đọc toàn bộ tệp (`whole`), không dùng direct I/O, lịch `static`, thu thập kết quả `local`. Phân biệt thời gian tính toán `compute_s` với tổng thời gian `total_s` (bao gồm cả đọc dữ liệu và các chi phí liên quan).

| Số luồng | Phong tính toán (ms) | Minh tính toán (ms) | Phong tổng (ms) | Minh tổng (ms) |
|---:|---:|---:|---:|---:|
| 1 | 94,473 | 213,938 | 172,976 | 339,647 |
| 2 | 49,023 | 111,914 | 127,925 | 234,093 |
| 3 | 33,071 | 96,739 | 116,659 | 228,969 |
| 4 | 27,443 | 72,127 | 106,571 | 218,476 |
| 6 | 23,864 | 69,304 | 104,870 | 208,557 |
| 8 | 20,022 | 61,003 | 104,582 | 185,673 |

![So sánh thời gian tính toán và tổng thời gian KMP](figures/kmp_comparison.png)

**Nhận xét:** Máy Phong đạt speedup tính toán 4,72 lần và speedup tổng thời gian 1,65 lần khi tăng từ 1 lên 8 luồng. Với máy Minh, các mức tương ứng là 3,51 và 1,83 lần. Ở 8 luồng, máy Phong nhanh hơn 3,05 lần về tính toán và 1,78 lần về tổng thời gian. I/O làm hạn chế mức tăng tốc toàn chương trình. Các lần đo KMP trong cấu hình đối chiếu đều cho 224 kết quả khớp và cùng mã hash `ed09521393432796` trên cả hai máy.

## 4. So sánh mức tăng tốc

![Speedup DOT và KMP so với 1 luồng của từng máy](figures/speedup_comparison.png)

| Chỉ tiêu (8 luồng) | Speedup Phong | Speedup Minh | Thời gian Minh / Phong |
|---|---:|---:|---:|
| DOT – reduction | 1,58× | 1,23× | 2,48× |
| KMP – tính toán | 4,72× | 3,51× | 3,05× |
| KMP – tổng thời gian | 1,65× | 1,83× | 1,78× |

## 5. Kết luận

- Máy Phong có CPU mới hơn, nhiều nhân và luồng hơn, bộ nhớ đệm lớn hơn và RAM có tốc độ danh định cao hơn máy Minh. Đây có thể là các yếu tố góp phần vào chênh lệch hiệu năng.
- Ở cùng 8 luồng, máy Phong có thời gian thấp hơn máy Minh ở cả DOT và KMP. KMP tận dụng tính toán song song tốt hơn DOT trong các cấu hình được xét; tuy nhiên chi phí đọc dữ liệu giới hạn speedup tổng thể.
- Hai máy có số lần đo, phiên bản GCC và phần cứng khác nhau. Kết quả phản ánh điều kiện đo thực tế, không thể quy toàn bộ mức chênh lệch cho số nhân CPU. Chưa đo trên máy Phong với số luồng lớn hơn 8 nên không kết luận về hiệu năng ở 10 hoặc 16 luồng.

## 6. Tái tạo biểu đồ

Script `plot_comparison.py` đọc trực tiếp CSV gốc và tạo lại 3 biểu đồ PNG. Từ thư mục gốc repository, chạy (thay đường dẫn máy Minh nếu tên thư mục thực tế khác):

```powershell
python results/may_phong/plot_comparison.py --minh results/may_minh
```

Script sử dụng pandas và Matplotlib. Không cần chạy benchmark lại.
