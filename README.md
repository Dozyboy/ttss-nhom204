# Tính toán song song: nhóm 204

Project cuối kỳ học phần Tính toán song song (MI4364), lớp 174399, GV Vũ Thành Nam. Viết bằng C++17 và OpenMP.

- **A1, bài chung:** tích vô hướng của hai vector.
- **A2, chủ đề 7:** tìm mọi vị trí xuất hiện của một hoặc nhiều mẫu trong tệp văn bản lớn (KMP, Aho-Corasick).

## Yêu cầu
- GCC có OpenMP. Windows: `winget install BrechtSanders.WinLibs.POSIX.UCRT`, rồi mở lại terminal.
- Python 3 với `numpy pandas matplotlib` để sinh dữ liệu, chạy thí nghiệm và vẽ hình.

## Biên dịch và kiểm thử
```powershell
.\build.ps1 -Test        # Windows (nếu bị chặn: powershell -ExecutionPolicy Bypass -File build.ps1 -Test)
```
```sh
make test                # Linux, hoặc Windows có make
```

## Chạy thử với dữ liệu mẫu
```powershell
.\build\search --file tests/data/mau.txt --patterns tests/data/mau_patterns.txt --threads 4 --reps 1 --out build/kq.txt
Get-Content build/kq.txt -Encoding utf8
.\build\dot --algo reduction --n 10000000 --threads 4
```
`--out` ghi mỗi dòng một lần khớp: vị trí byte (từ 0) và mẫu. Đáp án đúng nằm ở `tests/data/mau_ket_qua.txt`.

### Tham số của `search`
| Tham số | Giá trị | Mặc định |
|---|---|---|
| `--algo` | `kmp` (một mẫu), `ac`, `naive` | `ac` |
| `--threads` | số luồng; `0` là bản tuần tự | tối đa |
| `--io` | `whole` đọc toàn bộ, `block` theo khối, `double` hai bộ đệm | `whole` |
| `--block-kb` | cỡ khối đọc | 16384 |
| `--chunk-kb` | cỡ khối chia cho luồng; `0` là chia đều | 0 |
| `--sched` | `static`, `dynamic` | `static` |
| `--gather` | `local` (prefix sum), `critical` | `local` |
| `--direct` | `1` bỏ qua page cache (Windows) | 0 |

## Tái lập thí nghiệm
```sh
python scripts/gen_data.py        # sinh 1,6 GB dữ liệu vào data/, seed cố định
python scripts/env_info.py        # ghi cấu hình máy
python scripts/run_bench.py       # ghi thêm vào results/*_raw.csv; xóa tệp cũ nếu muốn đo lại từ đầu
python scripts/plot.py            # bảng tổng hợp và hình trong results/
python scripts/make_tex.py        # đưa số liệu và đoạn mã vào report/
```
Thử nhanh với 8 MB: thêm `--quick` cho `gen_data.py` và `run_bench.py`. Khi đo nên đóng các ứng dụng khác.

## Ý tưởng chính của bài tìm mẫu
Văn bản được chia khối cho các luồng. Mỗi luồng khởi động automat sớm `m_max - 1` byte trước khối của mình, và chỉ ghi nhận lần khớp có **byte cuối** nằm trong khối. Mỗi lần khớp có đúng một byte cuối, thuộc đúng một khối, nên không sót và không trùng. Kết quả từng khối được ghép bằng prefix sum, giữ đúng thứ tự.

## Thư mục
- `src/dot`, `src/search`, `src/common`: mã nguồn
- `tests`: kiểm thử và dữ liệu mẫu nhỏ
- `scripts`: sinh dữ liệu, đo, vẽ
- `results`: số liệu CSV/JSON và hình; `results/may_phong` là số đo trên máy thứ hai
- `report/`, `slides/`: báo cáo và slide (LaTeX, PDF là `main.pdf`)
- `docs/giai_thich.md`: giải thích thiết kế theo PCAM và mã nguồn

Không dùng thư viện ngoài cho phần C++. Slide dùng template HUST của Nguyễn Lê Hải Long. Đóng góp: `CONTRIBUTIONS.md`.

## Sử dụng AI
Nhóm có dùng Claude Code và ChatGPT hỗ trợ viết mã nguồn, kiểm thử, thí nghiệm, báo cáo, slide và tài liệu. Chi tiết từng lần dùng và cách kiểm chứng: `AI_USAGE.md`.
