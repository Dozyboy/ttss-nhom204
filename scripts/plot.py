"""Tổng hợp results/*_raw.csv thành bảng (median, min, max, IQR, speedup, efficiency) và vẽ hình."""
import os

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

R, FIG = "results/", "results/figures/"
CORES = 4  # số nhân vật lý
C = ["#14286E", "#AA1D2B", "#2F8F6B", "#D98B1F", "#7A5BA8", "#5B6472"]
plt.rcParams.update({"font.size": 10, "axes.spines.top": False, "axes.spines.right": False,
                     "axes.grid": True, "grid.color": "#E3E3E8", "axes.axisbelow": True,
                     "axes.prop_cycle": plt.cycler(color=C), "legend.frameon": False,
                     "figure.constrained_layout.use": True})


def summarize(df, keys, col):
    g = df.groupby(keys)[col]
    return pd.DataFrame({"reps": g.size(), "median": g.median(), "min": g.min(), "max": g.max(),
                         "iqr": g.quantile(.75) - g.quantile(.25)}).reset_index()


def save(fig, name):
    fig.savefig(FIG + name + ".pdf")
    fig.savefig(FIG + name + ".png", dpi=150)
    plt.close(fig)


def speed_axes(ax, title, top=8.3):
    ax.plot([1, 8], [1, 8], ls=":", color="#9A9AA5", label="Lý tưởng")
    ax.axvline(CORES, color="#C9C9D1", lw=1)
    ax.text(CORES + .1, .15, "4 nhân vật lý", color="#6B6B76", fontsize=8)
    ax.set(xlabel="Số luồng", ylabel="Speedup", title=title, xticks=[1, 2, 3, 4, 6, 8], ylim=(0, top))


def dot():
    raw = pd.read_csv(R + "dot_raw.csv")
    o = summarize(raw[raw.group == "overhead"], ["threads"], "time_s")
    o.to_csv(R + "overhead_summary.csv", index=False, float_format="%.6g")
    d = summarize(raw[raw.group == "dot"], ["algo", "n", "threads"], "time_s")
    base = d[d.algo == "seq"].set_index("n")["median"]
    d["speedup"] = d.n.map(base) / d["median"]
    d["efficiency"] = d.speedup / d.threads
    d.to_csv(R + "dot_summary.csv", index=False, float_format="%.6g")
    sizes = sorted(d.n.unique())
    fig, axs = plt.subplots(1, 2, figsize=(9, 3.7))
    for i, n in enumerate(sizes):
        x = d[(d.algo == "reduction") & (d.n == n)]
        axs[0].plot(x.threads, x.speedup, "o-", label=f"n = {n:,}".replace(",", "."))
    speed_axes(axs[0], "reduction theo cỡ vector")
    axs[0].legend(fontsize=8)
    names = {"reduction": "reduction", "critical": "critical (1 lần/luồng)", "padded": "ô riêng, có giãn cách",
             "false_sharing": "ô riêng, false sharing", "atomic": "atomic từng phần tử"}
    for a, lab in names.items():
        x = d[(d.algo == a) & (d.n == 10**6)]
        axs[1].plot(x.threads, x["median"] * 1e3, "o-", label=lab)
    axs[1].axhline(base[10**6] * 1e3, color="#5B6472", ls="--", lw=1, label="tuần tự")
    axs[1].set(yscale="log", xlabel="Số luồng", ylabel="Thời gian (ms, thang log)",
               title="Cách cộng dồn, n = 1.000.000", xticks=[1, 2, 3, 4, 6, 8])
    axs[1].legend(fontsize=7.5)
    save(fig, "dot")


def search():
    raw = pd.read_csv(R + "search_raw.csv")
    keys = ["group", "algo", "file", "patterns", "io", "direct", "block_kb", "threads", "chunk_kb", "sched", "gather"]
    d = summarize(raw, keys, "total_s")
    for c in ("build_s", "io_s", "compute_s", "gather_s", "wait_s", "peak_mb"):
        d[c] = raw.groupby(keys)[c].median().values
    d["matches"] = raw.groupby(keys)["matches"].first().values
    d["mb"] = raw.groupby(keys)["bytes"].first().values / 2**20
    d["mb_per_s"] = d.mb / d["median"]
    # Mốc tuần tự: cùng nhóm, thuật toán, tệp, số mẫu, cách đọc, cỡ khối đọc và threads = 0
    k = ["group", "algo", "file", "patterns", "io", "direct", "block_kb"]
    b = d[d.threads == 0][k + ["median", "compute_s"]].rename(columns={"median": "seq_total", "compute_s": "seq_compute"})
    d = d.merge(b, on=k, how="left")
    d["speedup"] = d.seq_total / d["median"]
    d["speedup_compute"] = d.seq_compute / d.compute_s
    d["efficiency"] = d.speedup / d.threads.where(d.threads > 0)
    d["efficiency_compute"] = d.speedup_compute / d.threads.where(d.threads > 0)
    d.to_csv(R + "search_summary.csv", index=False, float_format="%.6g")

    s = d[(d.group == "size") & (d.threads > 0)]
    fig, axs = plt.subplots(1, 2, figsize=(9, 3.7))
    for mb in sorted(s.mb.unique()):
        x = s[s.mb == mb]
        axs[0].plot(x.threads, x.speedup_compute, "o-", label=f"{mb:.0f} MB")
        axs[1].plot(x.threads, x.speedup, "o-", label=f"{mb:.0f} MB")
    speed_axes(axs[0], "Chỉ phần tìm kiếm")
    speed_axes(axs[1], "Toàn chương trình (kể cả đọc tệp)")
    axs[0].legend(fontsize=8)
    save(fig, "speedup")

    x = d[(d.group == "size") & (d.mb == s.mb.max())]
    fig, ax = plt.subplots(figsize=(6.2, 3.5))
    bottom = 0
    lab = ["tuần tự" if t == 0 else str(t) for t in x.threads]
    for c, l in (("build_s", "Dựng automat"), ("io_s", "Đọc tệp"), ("compute_s", "Tìm kiếm"), ("gather_s", "Gom kết quả")):
        ax.bar(lab, x[c].values, bottom=bottom, label=l, width=.65)
        bottom = bottom + x[c].values
    ax.set(xlabel="Số luồng", ylabel="Thời gian (s)", ylim=(0, 1.08 * bottom.max()), title=f"Thành phần thời gian, {s.mb.max():.0f} MB, 100 mẫu")
    ax.grid(axis="x", visible=False)
    ax.legend(fontsize=8)
    save(fig, "breakdown")

    x = d[d.group == "patterns"]
    fig, ax = plt.subplots(figsize=(6.2, 3.5))
    for t in (0, 4, 8):
        y = x[x.threads == t]
        ax.plot(y.patterns, y.mb / y.compute_s, "o-", label="tuần tự" if t == 0 else f"{t} luồng")
    ax.set(xscale="log", xlabel="Số mẫu (thang log)", ylabel="Thông lượng tìm kiếm (MB/s)",
           title="Ảnh hưởng của số mẫu", ylim=(0, None))
    ax.legend(fontsize=8)
    save(fig, "patterns")

    x = d[d.group == "chunk"]
    fig, ax = plt.subplots(figsize=(6.2, 3.5))
    order = [1, 4, 64, 1024, 16384, 0]
    names = ["1 KB", "4 KB", "64 KB", "1 MB", "16 MB", "chia đều"]
    for i, sc in enumerate(("static", "dynamic")):
        y = x[x.sched == sc].set_index("chunk_kb").loc[order]
        ax.bar([j + (i - .5) * .36 for j in range(6)], y.compute_s + y.gather_s, width=.34, label=sc)
    ax.set_xticks(range(6), names)
    ax.set(xlabel="Cỡ khối chia cho luồng", ylabel="Tìm kiếm + gom (s)", title="Cỡ khối và cách lập lịch, 8 luồng")
    ax.grid(axis="x", visible=False)
    ax.legend(fontsize=8)
    save(fig, "chunk")

    x = d[d.group == "io"]
    fig, axs = plt.subplots(1, 2, figsize=(9, 3.7), sharey=True)
    combos = [("whole", 0)] + [(io, kb) for kb in (1024, 16384, 65536) for io in ("block", "double")]
    lab = ["toàn bộ"] + [f"{'khối' if io == 'block' else '2 bộ đệm'}\n{kb // 1024} MB" for io, kb in combos[1:]]
    for ax, di in zip(axs, (0, 1)):
        for i, t in enumerate((0, 4)):
            y = x[(x.direct == di) & (x.threads == t)].set_index(["io", "block_kb"]).loc[combos]
            ax.bar([j + (i - .5) * .38 for j in range(7)], y["median"], width=.36, label="tuần tự" if t == 0 else "4 luồng")
        ax.set_xticks(range(7), lab, fontsize=7.5)
        ax.grid(axis="x", visible=False)
        ax.set_title("Đọc thẳng từ đĩa" if di else "Tệp đã ở page cache")
    axs[0].set_ylabel("Tổng thời gian (s)")
    axs[0].legend(fontsize=8)
    save(fig, "io")


if __name__ == "__main__":
    os.makedirs(FIG, exist_ok=True)
    dot()
    search()
    print("Đã ghi bảng tổng hợp và hình vào results/")
