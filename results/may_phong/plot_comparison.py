"""Tạo biểu đồ so sánh từ các CSV benchmark gốc của hai máy."""
import argparse
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

THREADS = [1, 2, 3, 4, 6, 8]
COLORS = {"Phong": "#2166AC", "Minh": "#D97706"}

def read_machine(folder):
    dot = pd.read_csv(folder / "dot_raw.csv")
    dot = dot[(dot.group == "dot") & (dot.algo == "reduction") &
              (dot.n == 50_000_000) & dot.threads.isin(THREADS)]
    kmp = pd.read_csv(folder / "search_raw.csv")
    kmp = kmp[(kmp.group == "kmp") & (kmp.algo == "kmp") &
              (kmp.file == "data/t256.txt") & (kmp.bytes == 268435456) &
              (kmp.patterns == 1) & (kmp.io == "whole") &
              (kmp.direct == 0) & (kmp.block_kb == 0) & (kmp.chunk_kb == 0) &
              (kmp.sched == "static") & (kmp.gather == "local") &
              kmp.threads.isin(THREADS)]
    dot_m = dot.groupby("threads").time_s.median().reindex(THREADS) * 1000
    kmp_m = kmp.groupby("threads")[["compute_s", "total_s"]].median().reindex(THREADS) * 1000
    if dot_m.isna().any() or kmp_m.isna().any().any():
        raise ValueError(f"Thiếu cấu hình benchmark trong {folder}")
    return {"dot": dot_m, "compute": kmp_m.compute_s, "total": kmp_m.total_s}

def draw(ax, data, metric, title, speedup=False):
    for name, values in data.items():
        y = values[metric]
        if speedup:
            y = y.loc[1] / y
        ax.plot(THREADS, y, color=COLORS[name], marker="o" if name == "Phong" else "s",
                linewidth=2.4, markersize=6, label=name)
    ax.set_title(title, fontweight="semibold", pad=12)
    ax.set_xlabel("Số luồng")
    ax.set_ylabel("Mức tăng tốc (lần)" if speedup else "Thời gian (ms)")
    ax.set_xticks(THREADS)
    ax.set_ylim(bottom=0)
    ax.grid(axis="y", color="#DDE3EB", linewidth=0.8)
    ax.set_axisbelow(True)
    ax.spines[["top", "right"]].set_visible(False)

def plot(phong, minh, output):
    data = {"Phong": read_machine(phong), "Minh": read_machine(minh)}
    output.mkdir(parents=True, exist_ok=True)
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 11,
                         "axes.labelcolor": "#344054", "text.color": "#182230",
                         "xtick.color": "#344054", "ytick.color": "#344054"})
    for filename, heading, charts, speedup, size in [
        ("dot_comparison.png", "DOT · 50 triệu phần tử", [("dot", "Reduction — thời gian tính toán")], False, (9, 5.1)),
        ("kmp_comparison.png", "KMP · Tệp văn bản 256 MiB", [("compute", "Thời gian tính toán"), ("total", "Tổng thời gian")], False, (11, 4.8)),
        ("speedup_comparison.png", "Mức tăng tốc so với 1 luồng", [("dot", "DOT · Reduction"), ("compute", "KMP · Tính toán"), ("total", "KMP · Tổng thời gian")], True, (13.2, 4.7)),
    ]:
        fig, axes = plt.subplots(1, len(charts), figsize=size, squeeze=False)
        fig.suptitle(heading, fontsize=18, fontweight="bold", y=.97)
        for ax, (metric, title) in zip(axes[0], charts):
            draw(ax, data, metric, title, speedup)
        handles, labels = axes[0][0].get_legend_handles_labels()
        fig.legend(handles, labels, loc="upper center", bbox_to_anchor=(.5,.89), ncol=2, frameon=False)
        fig.text(.5, .025, "Trung vị: Phong 5 lần đo · Minh 7 lần đo (dữ liệu ban đầu)", ha="center", fontsize=10, color="#475467")
        fig.tight_layout(rect=(0,.065,1,.80))
        fig.savefig(output / filename, dpi=180, facecolor="white")
        plt.close(fig)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--phong", type=Path, default=Path(__file__).resolve().parent,
                        help="Thư mục CSV của Phong")
    parser.add_argument("--minh", type=Path, required=True, help="Thư mục CSV của Minh")
    parser.add_argument("--out", type=Path, default=Path(__file__).resolve().parent / "figures")
    args = parser.parse_args()
    plot(args.phong, args.minh, args.out)
