"""Sinh dữ liệu thử nghiệm vào data/. Seed cố định nên chạy lại cho đúng tệp cũ.

python scripts/gen_data.py            # 64, 256, 1024 MB
python scripts/gen_data.py --quick    # chỉ 8 MB, để thử nhanh
"""
import argparse
import os
import numpy as np

MB = 1 << 20
PIECE = 8 * MB
MARK = b"MAUVATRANHGIOI"  # mẫu đặt vắt qua các mốc 1 MB


def vocabulary(rng, size=20000):
    words = set()
    while len(words) < size:
        k = int(rng.integers(3, 11))
        words.add(bytes(rng.integers(97, 123, k, dtype=np.uint8)))
    words = sorted(words)
    rng.shuffle(words)
    return words


def text_piece(rng, vocab, prob, size):
    """Ghép từ ngẫu nhiên theo phân phối Zipf, đúng `size` byte."""
    ids = rng.choice(len(vocab), size=size // 4, p=prob)
    s = b" ".join([vocab[i] for i in ids[: size // 6]])
    while len(s) < size:
        s += b" " + b" ".join([vocab[i] for i in rng.choice(len(vocab), size=size // 6, p=prob)])
    return bytearray(s[:size])


def write_text(path, mb, rng, vocab, prob, dense_prob=None):
    """dense_prob: nếu có, một phần tư đầu tệp dùng phân phối này (dữ liệu lệch)."""
    total = mb * MB
    with open(path, "wb") as f:
        for start in range(0, total, PIECE):
            pr = dense_prob if dense_prob is not None and start < total // 4 else prob
            piece = text_piece(rng, vocab, pr, PIECE)
            for off in range(MB, PIECE, MB):
                b = off - int(rng.integers(1, len(MARK)))
                piece[b:b + len(MARK)] = MARK
            f.write(piece)
    print(path, os.path.getsize(path) // MB, "MB")


def write_patterns(path, pats):
    with open(path, "wb") as f:
        f.write(b"\n".join(pats) + b"\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--quick", action="store_true")
    args = ap.parse_args()
    os.makedirs("data", exist_ok=True)

    rng = np.random.default_rng(204)
    vocab = vocabulary(rng)
    prob = 1.0 / np.arange(1, len(vocab) + 1)
    prob /= prob.sum()

    # Mẫu thưa: từ hiếm (hạng >= 8000), dài từ 6 ký tự. Mẫu dày: 10 từ hay gặp nhất.
    rare = [w for w in vocab[8000:] if len(w) >= 6]
    for k in (1, 10, 100, 1000, 5000):
        write_patterns(f"data/p{k}.txt", [MARK] + rare[: k - 1])
    write_patterns("data/pdense.txt", vocab[:10])

    top = np.zeros(len(vocab))
    top[:10] = 0.1
    if args.quick:
        write_text("data/t8.txt", 8, np.random.default_rng(8), vocab, prob)
        return
    for mb in (64, 256, 1024):
        write_text(f"data/t{mb}.txt", mb, np.random.default_rng(mb), vocab, prob)
    write_text("data/t256skew.txt", 256, np.random.default_rng(1), vocab, prob, top)


if __name__ == "__main__":
    main()
