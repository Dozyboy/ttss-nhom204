# Khai báo sử dụng AI

## Lịch sử
### 1
- Thời gian: 24/12/2026, 28/12/2026 (đưa so sánh hai máy vào báo cáo; bổ sung ghi chú dùng AI trong báo cáo, slide và tài liệu)
- Người sử dụng: Thiệu Quang Minh
- Công cụ/mô hình: Claude Code (Claude Opus)
- Mục đích: hỗ trợ viết mã nguồn, kiểm thử, script thí nghiệm, báo cáo, slide và tài liệu
- Prompt hoặc tóm tắt prompt: đưa yêu cầu của đề (tích vô hướng; tìm mẫu trong văn bản lớn, KMP/Aho-Corasick, xử lý ranh giới khối, so sánh cách đọc tệp), yêu cầu lập kế hoạch rồi cài đặt
- Kết quả: phần lớn mã nguồn, bộ kiểm thử, script, bản thảo báo cáo, slide và tài liệu trong kho này
- Phần đã sử dụng: toàn bộ các phần trên
- Chỉnh sửa của nhóm: chọn đề tài, phạm vi và yêu cầu; duyệt kế hoạch
- Kiểm chứng: so mọi phiên bản với bản vét cạn bằng bộ kiểm thử tự động (`make test`); số liệu đo thật trên máy của nhóm, lưu trong `results/`
- Commit/issue liên quan: các commit của Minh ngày 24/12/2026 và 28/12/2026 trong kho này

- [ ] Thành viên đã đọc lại toàn bộ mã nguồn, hiểu và giải thích được.

## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.


### 2

- Thời gian: 25/12/2026
- Người sử dụng: Đinh Hải Phong 
- Công cụ/mô hình:ChatGPT (GPT-6.2)
- Mục đích: Hỗ trợ thiết lập môi trường, xử lý lỗi kiểm thử, chạy benchmark, phân tích số liệu thực nghiệm và sử dụng GitHub.
- Prompt hoặc tóm tắt prompt: Yêu cầu hướng dẫn cài đặt Git, GCC và Python; chẩn đoán lỗi kiểm thử trên Windows; chạy benchmark DOT và KMP; phân tích mức tăng tốc khi tăng số luồng; viết nhận xét kết quả và hướng dẫn commit.
- Kết quả: Khắc phục lỗi kiểm thử bằng cách chuyển từ GCC 12.1.0 sang GCC 15.3.0; hỗ trợ phân tích số liệu benchmark và soạn nội dung README.md.
- Phần đã sử dụng: Hướng dẫn thao tác, xử lý lỗi và nội dung nhận xét trong `results/may_phong/README.md`.
- Chỉnh sửa và thực hiện của thành viên: Trực tiếp thiết lập môi trường, chạy kiểm thử, tạo dữ liệu, đo hiệu năng trên máy cá nhân và commit kết quả bằng tài khoản GitHub haiphong56.
- Kiểm chứng: Test DOT gồm 960 kiểm tra và Test Search gồm 88467 kiểm tra, đều không có lỗi. Benchmark được thực hiện 5 lần trên máy Intel Core i5-12600K, 10 nhân, 16 luồng, RAM 32 GB. Số liệu thực tế được lưu trong `results/may_phong/`.
- Commit/issue liên quan: `0267761` – Số liệu đo trên máy của Phong.

- [ ] Thành viên đã đọc lại toàn bộ mã nguồn, hiểu và giải thích được.
