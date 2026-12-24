# Kết quả benchmark trên máy Phong

## Cấu hình máy

- CPU: Intel Core i5-12600K, 10 nhân vật lý, 16 luồng logic.
- RAM: 32 GB (2 thanh, 3200 MHz).
- Hệ điều hành: Windows 10 Pro, chế độ High performance.
- Trình biên dịch: GCC 15.3.0 (WinLibs UCRT POSIX), C++17, -O3 -march=native -fopenmp -static.
- Mỗi cấu hình đo 5 lần, sử dụng trung vị thời gian để tính speedup.

## Nhận xét

- DOT (reduction, 50 triệu phần tử): thời gian giảm từ 30,882 ms ở 1 luồng xuống 19,515 ms ở 8 luồng, nhanh hơn 1,58 lần. Từ 4 đến 8 luồng, hiệu năng gần như bão hòa, có thể do giới hạn băng thông bộ nhớ.
- KMP (256 MB): thời gian tính toán giảm từ 94,473 ms xuống 20,022 ms khi tăng từ 1 lên 8 luồng, nhanh hơn 4,72 lần. Tổng thời gian giảm từ 172,976 ms xuống 104,582 ms, nhanh hơn 1,65 lần. Chi phí đọc dữ liệu làm hạn chế mức tăng tốc tổng thể. Các lần đo đều cho 224 kết quả khớp và cùng mã hash.
- Chưa có cấu hình và số liệu máy thành viên đối chiếu nên chưa thể kết luận mức chênh lệch giữa hai máy. Cần so sánh cùng thuật toán, kích thước dữ liệu, số luồng và điều kiện biên dịch.
