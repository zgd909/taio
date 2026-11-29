"""Sprawdzanie poprawnosci pliku wynikowego.

    python check.py wejscie.txt wynik.txt
    python check.py wejscie.txt wynik_aprox.txt --exact wynik_dokladny.txt --eps 0.01

Sprawdza format, sumy, to, czy podzbiory sa podzialem zbioru, sortowanie
i roznice. Z --exact dodatkowo porownuje wynik aproksymacji z optimum
i sprawdza gwarancje FPTAS: OPT <= (1 + eps) * z*, gdzie OPT i z* to sumy
mniejszego podzbioru w optimum i w aproksymacji.
"""

import argparse
import sys
from collections import Counter
from fractions import Fraction


def read_input(path):
    with open(path) as f:
        lines = [ln.split() for ln in f if ln.strip()]
    count = int(lines[0][0])
    return [list(map(int, ln)) for ln in lines[1:1 + count]]


def read_output(path):
    """Zwraca (count, k, [(sum, elems, [(sum, elems)...], diff), ...])."""
    with open(path) as f:
        raw = f.read().split("\n")
    head = raw[0].split()
    count, k = int(head[0]), int(head[1])
    blocks, i = [], 1
    for _ in range(count):
        if raw[i].strip() != "":
            raise ValueError(f"linia {i + 1}: oczekiwano pustej linii przed zbiorem")
        i += 1
        first = list(map(int, raw[i].split()))
        i += 1
        subs = []
        for _ in range(k):
            row = list(map(int, raw[i].split()))
            subs.append((row[0], row[1:]))
            i += 1
        diff = int(raw[i])
        i += 1
        blocks.append((first[0], first[1:], subs, diff))
    return count, k, blocks


def check(inp, out):
    sets = read_input(inp)
    count, k, blocks = read_output(out)
    errors = []
    if count != len(sets):
        errors.append(f"liczba zbiorow {count}, w wejsciu {len(sets)}")
    for no, (xs, (total, elems, subs, diff)) in enumerate(zip(sets, blocks), 1):
        tag = f"zbior {no}"
        if elems != xs:
            errors.append(f"{tag}: elementy nie zgadzaja sie z wejsciem")
        if total != sum(xs):
            errors.append(f"{tag}: zla suma zbioru")
        union = Counter()
        for s, e in subs:
            if s != sum(e):
                errors.append(f"{tag}: zla suma podzbioru {e}")
            if e != sorted(e, reverse=True):
                errors.append(f"{tag}: podzbior nieposortowany {e}")
            union.update(e)
        if union != Counter(xs):
            errors.append(f"{tag}: podzbiory nie sa podzialem zbioru")
        rows = [e for _, e in subs]
        if rows != sorted(rows, reverse=True):
            errors.append(f"{tag}: podzbiory nieposortowane leksykograficznie")
        sums = [s for s, _ in subs]
        if diff != max(sums) - min(sums):
            errors.append(f"{tag}: zla roznica")
    return blocks, errors


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("wejscie")
    ap.add_argument("wynik")
    ap.add_argument("--exact")
    ap.add_argument("--eps", type=str, default="0.01")
    a = ap.parse_args()

    blocks, errors = check(a.wejscie, a.wynik)
    if a.exact:
        ex_blocks, ex_errors = check(a.wejscie, a.exact)
        errors += ["dokladny: " + e for e in ex_errors]
        eps = Fraction(a.eps)
        for no, (ap_b, ex_b) in enumerate(zip(blocks, ex_blocks), 1):
            total, d_ap, d_ex = ap_b[0], ap_b[3], ex_b[3]
            if d_ap < d_ex:
                errors.append(f"zbior {no}: aproksymacja lepsza od optimum ({d_ap} < {d_ex})")
            z_ap, opt = (total - d_ap) // 2, (total - d_ex) // 2
            if opt > (1 + eps) * z_ap:
                errors.append(f"zbior {no}: zlamana gwarancja FPTAS")

    if errors:
        print(f"BLAD ({len(errors)}):")
        for e in errors[:20]:
            print("  " + e)
        sys.exit(1)
    print(f"OK: {len(blocks)} zbiorow")


if __name__ == "__main__":
    main()
