"""Generator plikow wejsciowych w formacie wspolnym.

Przyklad:
    python gen.py out.txt --sets 5 --n 20 --digits 6 --seed 1
    python gen.py out.txt --sets 5 --n 20 --digits 30 --mode tak

Tryby:
    losowy  liczby losowe o co najwyzej --digits cyfrach
    tak     zbior, ktory na pewno da sie podzielic na dwa o rownych sumach
            (losujemy polowe, a druga polowe skladamy z tej samej sumy)
"""

import argparse
import random


def random_number(rng, digits):
    return rng.randint(1, 10 ** digits - 1)


def split_sum(rng, total, parts):
    """Rozbija total na parts liczb naturalnych (>= 1)."""
    if parts == 1:
        return [total]
    cuts = set()
    while len(cuts) < parts - 1:
        cuts.add(rng.randint(1, total - 1))
    cuts = sorted(cuts)
    return [b - a for a, b in zip([0] + cuts, cuts + [total])]


def make_set(rng, n, digits, mode):
    if mode == "losowy" or n < 2:
        return [random_number(rng, digits) for _ in range(n)]
    left = [random_number(rng, digits) for _ in range(n // 2)]
    total = sum(left)
    parts = min(n - n // 2, total)
    right = split_sum(rng, total, parts)
    xs = left + right
    rng.shuffle(xs)
    return xs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("plik")
    ap.add_argument("--sets", type=int, default=1)
    ap.add_argument("--n", type=int, default=10)
    ap.add_argument("--digits", type=int, default=3)
    ap.add_argument("--mode", choices=["losowy", "tak"], default="losowy")
    ap.add_argument("--seed", type=int, default=0)
    a = ap.parse_args()

    rng = random.Random(a.seed)
    with open(a.plik, "w", newline="\n") as f:
        f.write(f"{a.sets}\n")
        for _ in range(a.sets):
            xs = make_set(rng, a.n, a.digits, a.mode)
            f.write(" ".join(map(str, xs)) + "\n")


if __name__ == "__main__":
    main()
