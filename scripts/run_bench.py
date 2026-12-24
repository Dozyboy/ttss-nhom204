"""Chạy toàn bộ thí nghiệm, ghi từng lần đo vào results/dot_raw.csv và results/search_raw.csv.

Chạy theo vòng: mỗi vòng đo mỗi cấu hình một lần, theo thứ tự ngẫu nhiên. Nhờ vậy tải nền
thay đổi theo thời gian được rải đều cho các cấu hình, không dồn vào một cấu hình.

python scripts/run_bench.py                 # tất cả
python scripts/run_bench.py --only dot,io   # một số nhóm
python scripts/run_bench.py --quick         # thử nhanh, ghi vào results/quick_*.csv
python scripts/run_bench.py --out results/may2   # đo trên máy khác, ghi vào thư mục riêng
"""
import argparse
import csv
import os
import random
import subprocess
import time

THREADS = [1, 2, 3, 4, 6, 8]


def prime(path):
    """Đọc lướt tệp để chắc chắn nó đang ở page cache."""
    with open(path, "rb", buffering=0) as f:
        buf = bytearray(1 << 24)
        while f.readinto(buf):
            pass


def run(rnd, exe, group, out, **kw):
    cmd = [os.path.join("build", exe)]
    for k, v in kw.items():
        cmd += ["--" + k.replace("_", "-"), str(v)]
    if "file" in kw and not kw.get("direct"):
        prime(kw["file"])
    t = time.time()
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"{' '.join(cmd)}\n{r.stderr}")
    rows = list(csv.DictReader(r.stdout.splitlines()))
    new = not os.path.exists(out)
    with open(out, "a", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, ["group"] + list(rows[0]))
        if new:
            w.writeheader()
        for row in rows:
            w.writerow({"group": group, **row, "rep": rnd})
    print(f"vong {rnd} [{time.time() - t:5.1f}s] {group}: {' '.join(cmd[1:])}", flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="dot,size,kmp,patterns,chunk,skew,gather,io")
    ap.add_argument("--reps", type=int, default=7)
    ap.add_argument("--quick", action="store_true")
    ap.add_argument("--out", default="results")
    a = ap.parse_args()
    q, only = a.quick, a.only.split(",")
    os.makedirs(a.out, exist_ok=True)
    pre = a.out + ("/quick_" if q else "/")
    fd, fs = pre + "dot_raw.csv", pre + "search_raw.csv"
    threads = [1, 4] if q else THREADS
    mid = "data/t8.txt" if q else "data/t256.txt"
    small = "data/t8.txt" if q else "data/t64.txt"
    big = "data/t8.txt" if q else "data/t1024.txt"

    jobs = []

    def search(group, **kw):
        jobs.append(("search", group, fs, dict(reps=1, warmup=0, **kw)))

    def dot(group="dot", **kw):
        jobs.append(("dot", group, fd, dict(reps=1, **kw)))

    if "dot" in only:
        for n in [10**5, 10**6] if q else [10**5, 4 * 10**5, 10**6, 10**7, 5 * 10**7]:
            for algo in ("seq", "seq_simd"):
                dot(algo=algo, n=n, threads=1)
            for algo in ("reduction", "reduction_simd", "critical", "false_sharing", "padded"):
                for p in threads:
                    dot(algo=algo, n=n, threads=p)
        for p in threads:  # atomic rất chậm: chỉ đo ở một cỡ
            dot(algo="atomic", n=10**6, threads=p, inner=1)
        for p in threads:  # vector 1 phần tử: chỉ còn chi phí tạo và hợp nhất luồng
            dot("overhead", algo="reduction", n=1, threads=p, inner=2000)
    if "size" in only:  # Aho-Corasick 100 mẫu theo cỡ dữ liệu và số luồng
        for f in dict.fromkeys((small, mid, big)):
            for p in [0] + threads:
                search("size", algo="ac", file=f, patterns="data/p100.txt", threads=p)
    if "kmp" in only:
        for p in [0] + threads:
            search("kmp", algo="kmp", file=mid, patterns="data/p1.txt", threads=p)
    if "patterns" in only:  # số mẫu => cỡ bảng chuyển so với cache
        for k in (1, 10, 100, 1000, 5000):
            for p in (0, 4, 8):
                search("patterns", algo="ac", file=mid, patterns=f"data/p{k}.txt", threads=p)
    if "chunk" in only:
        for sched in ("static", "dynamic"):
            for kb in (1, 4, 64, 1024, 16384, 0):
                search("chunk", algo="ac", file=mid, patterns="data/p100.txt", threads=8,
                       sched=sched, chunk_kb=kb)
    if "skew" in only:  # một phần tư đầu tệp dày đặc kết quả
        f = "data/t8.txt" if q else "data/t256skew.txt"
        search("skew", algo="ac", file=f, patterns="data/pdense.txt", threads=0)
        for sched, kb in (("static", 0), ("static", 1024), ("dynamic", 1024)):
            search("skew", algo="ac", file=f, patterns="data/pdense.txt", threads=4, sched=sched, chunk_kb=kb)
    if "gather" in only:
        for p in (1, 4, 8):
            for g in ("local", "critical"):
                search("gather", algo="ac", file=small, patterns="data/pdense.txt", threads=p,
                       chunk_kb=1024, gather=g)
    if "io" in only:
        for direct in (0, 1):
            for p in (0, 4):
                search("io", algo="ac", file=big, patterns="data/p100.txt", threads=p, io="whole", direct=direct)
                for kb in (1024, 16384, 65536):
                    for io in ("block", "double"):
                        search("io", algo="ac", file=big, patterns="data/p100.txt", threads=p, io=io,
                               direct=direct, block_kb=kb)

    rng = random.Random(204)
    for rnd in range(1, a.reps + 1):
        rng.shuffle(jobs)
        for exe, group, out, kw in jobs:
            run(rnd, exe, group, out, **kw)


if __name__ == "__main__":
    main()
