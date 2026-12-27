"""Sinh report/so_lieu.tex (macro và bảng) từ CSV, để báo cáo và slide không chứa số gõ tay."""
import json
import os

import pandas as pd

R = "results/"
out = ["% Tệp này do scripts/make_tex.py sinh ra từ results/. Không sửa tay."]


def vn(x, nd=2):
    return f"{x:,.{nd}f}".replace(",", "@").replace(".", "{,}").replace("@", ".")


def mac(name, val):
    out.append(f"\\newcommand{{\\{name}}}{{{val}}}")


def table(name, head, rows):
    body = "\n".join(" & ".join(map(str, r)) + r"\\" for r in rows)
    out.append(f"\\newcommand{{\\{name}}}{{%\n\\toprule\n{head}\\\\\\midrule\n{body}\n\\bottomrule}}")


def states(k):
    pats = open(f"data/p{k}.txt", "rb").read().split()
    return 1 + len({p[:i] for p in pats for i in range(1, len(p) + 1)})


d = pd.read_csv(R + "dot_summary.csv")
o = pd.read_csv(R + "overhead_summary.csv").set_index("threads")
s = pd.read_csv(R + "search_summary.csv")
raw = pd.read_csv(R + "search_raw.csv")
env = json.load(open(R + "env.json", encoding="utf-8"))


def D(algo, n, p=1):
    return d[(d.algo == algo) & (d.n == n) & (d.threads == p)].iloc[0]


def S(**kw):
    x = s
    for k, v in kw.items():
        x = x[x[k] == v]
    assert len(x) == 1, (kw, len(x))
    return x.iloc[0]


N = {100000: "10^5", 400000: r"4\cdot 10^5", 1000000: "10^6", 10000000: "10^7", 50000000: r"5\cdot 10^7"}
T = [1, 2, 3, 4, 6, 8]

# ---- môi trường
mac("mGcc", env["compiler"].split()[-1])
mac("mPython", env["python"])
mac("mNumpy", env["numpy"])
mac("mPandas", env["pandas"])
mac("mMpl", env["matplotlib"])
mac("mSoLanDo", vn(len(raw) + len(pd.read_csv(R + "dot_raw.csv")), 0))

# ---- tích vô hướng
table("bangDot", "$n$ & Dữ liệu & Tuần tự (ms) & " + " & ".join(f"$p={p}$" for p in T),
      [[f"${N[n]}$", f"{vn(16 * n / 2**20, 1)} MB", vn(D("seq", n)["median"] * 1e3, 3)]
       + [vn(D("reduction", n, p).speedup) for p in T] for n in N])
lab = {"seq": "tuần tự", "seq_simd": "tuần tự + SIMD", "reduction": "reduction", "reduction_simd": "reduction + SIMD",
       "critical": "critical một lần/luồng", "padded": "ô riêng có giãn cách",
       "false_sharing": "ô riêng, false sharing", "atomic": "atomic từng phần tử"}
rows = []
for a, l in lab.items():
    r = D(a, 10**6, 1 if a.startswith("seq") else 4)
    rows.append([l, r.threads] + [vn(r[c] * 1e3, 3) for c in ("median", "min", "max", "iqr")] + [vn(r.speedup)])
table("bangCach", "Phiên bản & Luồng & Median & Min & Max & IQR & Speedup", rows)
table("bangOverhead", "Số luồng & " + " & ".join(map(str, T)),
      [["Chi phí (\\textmu s)"] + [vn(o.loc[p, "median"] * 1e6, 1) for p in T]])
mac("mOverBon", vn(o.loc[4, "median"] * 1e6, 0))
mac("mSeqNho", vn(D("seq", 100000)["median"] * 1e6, 0))
mac("mDotNhoBon", vn(D("reduction", 100000, 4).speedup))
t1 = D("seq", 100000)["median"]
mac("mDotNhoDuDoan", vn(t1 / (t1 / 4 + o.loc[4, "median"])))
mac("mDotVuaBon", vn(D("reduction", 400000, 4).speedup))
mac("mDotLonBon", vn(D("reduction", 10**7, 4).speedup))
mac("mDotLonTam", vn(D("reduction", 10**7, 8).speedup))
mac("mBangThongMot", vn(16e7 / D("seq", 10**7)["median"] / 1e9, 1))
mac("mBangThongTam", vn(16e7 / D("reduction", 10**7, 8)["median"] / 1e9, 1))
mac("mSimdNho", vn(D("seq_simd", 100000).speedup))
mac("mSimdLon", vn(D("seq_simd", 10**7).speedup))
mac("mAtomicBon", vn(D("atomic", 10**6, 4)["median"] / D("seq", 10**6)["median"], 0))
mac("mFsBa", vn(D("false_sharing", 400000, 4).speedup))
mac("mPadBa", vn(D("padded", 400000, 4).speedup))

# ---- tìm mẫu: cỡ dữ liệu và số luồng
rows = []
for mb in (64, 256, 1024):
    for p in [0] + T:
        r = S(group="size", mb=mb, threads=p)
        rows.append([f"{mb} MB" if p == 0 else "", "tuần tự" if p == 0 else p] +
                    [vn(r[c], 3) for c in ("median", "min", "max", "iqr", "io_s", "compute_s")] +
                    (["--"] * 3 if p == 0 else [vn(r.speedup), vn(r.efficiency), vn(r.speedup_compute)]))
    if mb != 1024:
        rows[-1][-1] += r"\\\midrule %"
table("bangSize", "Dữ liệu & Luồng & Median & Min & Max & IQR & Đọc & Tìm & $S$ & $E$ & $S_{\\text{tìm}}$", rows)
q = S(group="size", mb=1024, threads=0)
f = 1 - q.compute_s / q["median"]
amd = lambda p: 1 / (f + (1 - f) / p)
mac("mF", vn(100 * f, 1))
mac("mAmdMax", vn(1 / f, 1))
table("bangAmdahl", "Số luồng & " + " & ".join(map(str, T)),
      [["Amdahl dự đoán"] + [vn(amd(p)) for p in T],
       ["Đo được"] + [vn(S(group="size", mb=1024, threads=p).speedup) for p in T]])
for p, w in ((4, "Bon"), (8, "Tam")):
    r = S(group="size", mb=1024, threads=p)
    mac("mS" + w, vn(r.speedup))
    mac("mE" + w, vn(r.efficiency))
    mac("mSt" + w, vn(r.speedup_compute))
    mac("mEt" + w, vn(r.efficiency_compute))
    mac("mT" + w, vn(r["median"]))
    mac("mAmd" + w, vn(amd(p)))
mac("mTseq", vn(q["median"]))
mac("mKhopLon", vn(q.matches, 0))

# ---- KMP
k0 = S(group="kmp", threads=0)
a0 = S(group="patterns", patterns=1, threads=0)
mac("mKmpMbs", vn(k0.mb / k0.compute_s, 0))
mac("mAcMbs", vn(a0.mb / a0.compute_s, 0))
table("bangKmp", "Số luồng & tuần tự & " + " & ".join(map(str, T)),
      [["Tìm kiếm (ms)"] + [vn(S(group="kmp", threads=p).compute_s * 1e3, 0) for p in [0] + T],
       ["$S_{\\text{tìm}}$", "--"] + [vn(S(group="kmp", threads=p).speedup_compute) for p in T],
       ["$S$ toàn chương trình", "--"] + [vn(S(group="kmp", threads=p).speedup) for p in T]])

# ---- số mẫu
rows = []
for k in (1, 10, 100, 1000, 5000):
    x = {p: S(group="patterns", patterns=k, threads=p) for p in (0, 4, 8)}
    st = states(k)
    rows.append([vn(k, 0), vn(st, 0), (vn(st, 0) + " KB") if st < 1024 else vn(st / 1024, 1) + " MB",
                 vn(x[0].build_s * 1e3, 1), vn(x[0].matches, 0)] +
                [vn(x[p].mb / x[p].compute_s, 0) for p in (0, 4, 8)] + [vn(x[4].speedup_compute), vn(x[8].speedup_compute)])
table("bangMau", "Số mẫu & Trạng thái & Bảng & Dựng (ms) & Số khớp & Tuần tự & 4 luồng & 8 luồng & $S_4$ & $S_8$", rows)

# ---- cỡ khối
rows = []
for kb, l in ((1, "1 KB"), (4, "4 KB"), (64, "64 KB"), (1024, "1 MB"), (16384, "16 MB"), (0, "chia đều")):
    x = [S(group="chunk", chunk_kb=kb, sched=c) for c in ("static", "dynamic")]
    rows.append([l] + [vn(1e3 * (r.compute_s + r.gather_s), 0) for r in x])
table("bangKhoi", "Cỡ khối & static (ms) & dynamic (ms)", rows)

# ---- dữ liệu lệch
g0 = S(group="skew", threads=0)
rows = [["tuần tự", "--", vn(g0.compute_s, 3), "--", vn(g0["median"], 3), "--"]]
for c, kb, l in (("static", 0, "chia đều"), ("static", 1024, "1 MB"), ("dynamic", 1024, "1 MB")):
    r = S(group="skew", threads=4, sched=c, chunk_kb=kb)
    rows.append([c, l, vn(r.compute_s, 3), vn(r.speedup_compute), vn(r["median"], 3), vn(r.speedup)])
table("bangLech", "Lịch & Cỡ khối & Tìm (s) & $S_{\\text{tìm}}$ & Tổng (s) & $S$", rows)
mac("mKhopLech", vn(g0.matches / 1e6, 1))
mac("mLechDeu", vn(S(group="skew", threads=4, sched="static", chunk_kb=0).speedup_compute))
mac("mLechStatic", vn(S(group="skew", threads=4, sched="static", chunk_kb=1024).speedup_compute))
mac("mLechDong", vn(S(group="skew", threads=4, sched="dynamic").speedup_compute))

# ---- gom kết quả
rows = []
for p in (1, 4, 8):
    a, b = (S(group="gather", threads=p, gather=g) for g in ("local", "critical"))
    rows.append([p] + [vn(1e3 * v, 0) for v in (a.compute_s, a.gather_s, b.compute_s, b.gather_s)]
                + [vn((b.compute_s + b.gather_s) / (a.compute_s + a.gather_s))])
table("bangGom", "Luồng & Tìm & Gom & Tìm & Gom & Tỉ lệ", rows)
mac("mGomBon", rows[1][-1])
mac("mGomTam", rows[2][-1])

# ---- cách đọc tệp
rows = []
nm = {"whole": "toàn bộ", "block": "theo khối", "double": "hai bộ đệm"}
for io, kb in [("whole", 0)] + [(i, k) for k in (1024, 16384, 65536) for i in ("block", "double")]:
    r = [S(group="io", io=io, block_kb=kb, direct=di, threads=p) for di in (0, 1) for p in (0, 4)]
    rows.append([nm[io], "--" if io == "whole" else f"{kb // 1024} MB"] + [vn(x["median"]) for x in r] + [vn(r[1].peak_mb, 0)])
table("bangIO", "Cách đọc & Khối & tuần tự & 4 luồng & tuần tự & 4 luồng & RAM đỉnh (MB)", rows)
I = lambda io, kb, di, p: S(group="io", io=io, block_kb=kb, direct=di, threads=p)
mac("mDiaMbs", vn(1024 / I("block", 16384, 1, 0).io_s, 0))
mac("mCacheGbs", vn(1 / I("block", 16384, 0, 0).io_s, 1))
mac("mDiaKhoi", vn(I("block", 16384, 1, 4)["median"]))
mac("mDiaDoi", vn(I("double", 16384, 1, 4)["median"]))
mac("mDiaDoiLoi", vn(100 * (1 - I("double", 16384, 1, 4)["median"] / I("block", 16384, 1, 4)["median"]), 0))
mac("mDiaDoiLoiSeq", vn(100 * (1 - I("double", 16384, 1, 0)["median"] / I("block", 16384, 1, 0)["median"]), 0))
mac("mCacheKhoi", vn(I("block", 16384, 0, 4)["median"]))
mac("mCacheDoi", vn(I("double", 16384, 0, 4)["median"]))
mac("mRamToanBo", vn(I("whole", 0, 0, 4).peak_mb, 0))
mac("mRamKhoi", vn(I("block", 16384, 0, 4).peak_mb, 0))
mac("mRamDoi", vn(I("double", 16384, 0, 4).peak_mb, 0))

# ---- so sánh hai máy (số liệu của Phong trong results/may_phong)
P = R + "may_phong/"
dots, kmps = [], []
for folder in (P, R):
    x = pd.read_csv(folder + "dot_raw.csv")
    x = x[x.group == "dot"].groupby(["algo", "n", "threads"]).time_s.median()
    dots.append(lambda n, p, x=x: x["seq", n, 1] / x["reduction", n, p])
    y = pd.read_csv(folder + "search_raw.csv")
    y = y[y.group == "kmp"]
    kmps.append((y.groupby("threads")[["compute_s", "total_s"]].median(), set(zip(y.matches, y.hash))))
assert kmps[0][1] == kmps[1][1] and len(kmps[0][1]) == 1, "hai máy cho kết quả khớp khác nhau"
table("bangHaiMayDot", "$n$ & Dữ liệu & " + " & ".join(f"$p={p}$" for p in (2, 4, 8)) + " & " + " & ".join(f"$p={p}$" for p in (2, 4, 8)),
      [[f"${N[n]}$", f"{vn(16 * n / 2**20, 1)} MB"] + [vn(g(n, p)) for g in dots for p in (2, 4, 8)] for n in N])
rows = []
for p in [0] + T:
    row = ["tuần tự" if p == 0 else p]
    for m, _ in kmps:
        row += [vn(m.compute_s[p] * 1e3, 0), vn(m.total_s[p] * 1e3, 0)]
        row += ["--", "--"] if p == 0 else [vn(m.compute_s[0] / m.compute_s[p]), vn(m.total_s[0] / m.total_s[p])]
    rows.append(row)
table("bangHaiMayKmp", "Luồng & Tìm & Tổng & $S_{\\text{tìm}}$ & $S$ & Tìm & Tổng & $S_{\\text{tìm}}$ & $S$", rows)
for (m, _), g, w in zip(kmps, dots, ("Phong", "Minh")):
    mac("mHmTim" + w, vn(m.compute_s[0] / m.compute_s[8]))
    mac("mHmTong" + w, vn(m.total_s[0] / m.total_s[8]))
    mac("mHmDocTiLe" + w, vn(100 * (1 - m.compute_s[0] / m.total_s[0]), 0))
    mac("mHmDotTrieu" + w, vn(g(10**6, 8)))
    mac("mHmDotLon" + w, vn(g(5 * 10**7, 8)))
mac("mHmNhanhTim", vn(kmps[1][0].compute_s[8] / kmps[0][0].compute_s[8]))
mac("mHmNhanhTong", vn(kmps[1][0].total_s[8] / kmps[0][0].total_s[8]))
mac("mHmKhop", vn(next(iter(kmps[0][1]))[0], 0))

open("report/so_lieu.tex", "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n")

# ---- trích mã nguồn: từ dòng chứa `a` đến dòng đầu tiên sau đó bằng đúng `b`
def code(name, path, a, b):
    lines = open(path, encoding="utf-8").read().split("\n")
    i = next(k for k, l in enumerate(lines) if a in l)
    j = next(k for k in range(i, len(lines)) if lines[k] == b)
    lines = lines[i:j + 1]
    pad = min(len(l) - len(l.lstrip()) for l in lines if l.strip() and not l.startswith("#"))
    lines = [l if l.startswith("#") else l[pad:] for l in lines]
    with open(f"report/ma/{name}.tex", "w", encoding="utf-8", newline="\n") as f:
        f.write("\\begin{ma}\n" + "\n".join(lines) + "\n\\end{ma}\n")


os.makedirs("report/ma", exist_ok=True)
code("reduction", "src/dot/dot.cpp", "double dot_reduction(", "}")
code("ac_scan", "src/search/aho_corasick.hpp", "for (std::size_t i = from", "        }")
code("song_song", "src/search/parallel.hpp", "// Mỗi khối có vector riêng", "}")
code("ac_dung", "src/search/aho_corasick.hpp", "explicit AhoCorasick(", "    }")
code("kmp_dung", "src/search/kmp.hpp", "explicit Kmp(", "    }")
code("kmp_scan", "src/search/kmp.hpp", "void scan(", "    }")
code("hai_bo_dem", "src/search/file_io.hpp", "// Chiến lược 3", "}")
print(len(out) - 1, "macro/bảng, 7 đoạn mã")
