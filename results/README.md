# Kết quả thí nghiệm
- `env.json`: cấu hình máy, compiler, cờ biên dịch.
- `dot_raw.csv`, `search_raw.csv`: từng lần đo. Đo theo 7 vòng, mỗi vòng chạy mọi cấu hình theo thứ tự ngẫu nhiên.
- `*_summary.csv`, `figures/`: do `scripts/plot.py` tạo ra từ các tệp trên.
- `lan1/`: lần đo đầu, các lần lặp chạy liền nhau. Tải nền của máy thay đổi giữa buổi nên cùng một cấu hình lệch tới 39% giữa hai nhóm; không dùng trong báo cáo, giữ lại để đối chiếu.

Script đo và vẽ được viết với sự hỗ trợ của AI; số liệu là số đo thật trên máy của nhóm. Xem `AI_USAGE.md`.
