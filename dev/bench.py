"""Testy czasowe i jakosciowe obu programow.

    python bench.py [nazwa_serii ...]

Bez argumentow uruchamia wszystkie serie. Wyniki (CSV) trafiaja do
dev/wyniki/. Czas to czas samego algorytmu wypisywany przez program
(bez wczytywania i zapisu pliku), w milisekundach.
"""

import csv
import os
import random
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
EXE = os.path.join(ROOT, "Exe")
OUT = os.path.join(HERE, "wyniki")
LINE = re.compile(r"Zbior (\d+): n = (\d+), (TAK|NIE), roznica = (\d+), czas = ([\d.]+) ms")


def write_input(path, sets):
    with open(path, "w", newline="\n") as f:
        f.write(f"{len(sets)}\n")
        for xs in sets:
            f.write(" ".join(map(str, xs)) + "\n")


def run(program, sets, eps=None):
    """Uruchamia program na zbiorach, zwraca liste (tak, roznica, czas_ms)."""
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "dane.txt")
        write_input(path, sets)
        cmd = [os.path.join(EXE, program + ".exe"), path, "2"]
        if eps is not None:
            cmd.append(str(eps))
        res = subprocess.run(cmd, capture_output=True, text=True, check=True)
    rows = []
    for m in LINE.finditer(res.stdout):
        rows.append((m.group(3) == "TAK", int(m.group(4)), float(m.group(5))))
    assert len(rows) == len(sets), res.stdout + res.stderr
    return rows


def rand_set(rng, n, digits):
    return [rng.randint(1, 10 ** digits - 1) for _ in range(n)]


def odd_set(rng, n, digits):
    """Zbior o nieparzystej sumie: rownego podzialu nie ma, wiec algorytm
    dokladny musi przejrzec wszystkie maski (przypadek pesymistyczny)."""
    xs = rand_set(rng, n, digits)
    if sum(xs) % 2 == 0:
        xs[0] += 1 if xs[0] < 10 ** digits - 1 else -1
    return xs


def tak_set(rng, n, digits):
    """Zbior, ktory na pewno da sie podzielic na dwa o rownych sumach."""
    left = rand_set(rng, n // 2, digits)
    total, parts = sum(left), n - n // 2
    cuts = set()
    while len(cuts) < parts - 1:
        cuts.add(rng.randint(1, total - 1))
    cuts = sorted(cuts)
    right = [b - a for a, b in zip([0] + cuts, cuts + [total])]
    xs = left + right
    rng.shuffle(xs)
    return xs


def save(name, header, rows):
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, name + ".csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(header)
        w.writerows(rows)
    print(f"zapisano {name}.csv ({len(rows)} wierszy)", flush=True)


def stats(times):
    return sum(times) / len(times), max(times)


REPS = 3


def seria_dokladny_n():
    """Algorytm dokladny: czas od n, przypadek pesymistyczny."""
    rng = random.Random(101)
    rows = []
    for n in range(4, 31):
        sets = [odd_set(rng, n, 6) for _ in range(REPS)]
        t = [r[2] for r in run("dokladny", sets)]
        rows.append((n, *stats(t)))
        print(f"  dokladny n={n}: {rows[-1][1]:.1f} ms", flush=True)
        if max(t) > 20000:
            break
    save("dokladny_n", ["n", "sredni_ms", "max_ms"], rows)


def seria_dokladny_cyfry():
    """Algorytm dokladny: czas od dlugosci liczb przy stalym n."""
    rng = random.Random(102)
    rows = []
    for digits in [5, 10, 20, 40, 80, 160, 320]:
        sets = [odd_set(rng, 20, digits) for _ in range(REPS)]
        t = [r[2] for r in run("dokladny", sets)]
        rows.append((digits, *stats(t)))
        print(f"  dokladny cyfry={digits}: {rows[-1][1]:.1f} ms", flush=True)
    save("dokladny_cyfry", ["cyfry", "sredni_ms", "max_ms"], rows)


def seria_fptas_n():
    """FPTAS: czas od n przy stalym eps i dlugosci liczb."""
    rng = random.Random(201)
    rows = []
    for n in [25, 50, 75, 100, 150, 200, 250, 300, 400, 500]:
        sets = [rand_set(rng, n, 20) for _ in range(REPS)]
        t = [r[2] for r in run("aproksymacyjny", sets, 0.01)]
        rows.append((n, *stats(t)))
        print(f"  fptas n={n}: {rows[-1][1]:.1f} ms", flush=True)
    save("fptas_n", ["n", "sredni_ms", "max_ms"], rows)


def seria_fptas_eps():
    """FPTAS: czas od eps przy stalym n i dlugosci liczb."""
    rng = random.Random(202)
    sets = [rand_set(rng, 100, 20) for _ in range(REPS)]
    rows = []
    for eps in [1, 0.5, 0.2, 0.1, 0.05, 0.02, 0.01, 0.005, 0.002, 0.001]:
        t = [r[2] for r in run("aproksymacyjny", sets, eps)]
        rows.append((eps, *stats(t)))
        print(f"  fptas eps={eps}: {rows[-1][1]:.1f} ms", flush=True)
    save("fptas_eps", ["eps", "sredni_ms", "max_ms"], rows)


def seria_fptas_cyfry():
    """FPTAS: czas od dlugosci liczb przy stalym n i eps."""
    rng = random.Random(203)
    rows = []
    for digits in [3, 5, 10, 20, 40, 80, 160]:
        sets = [rand_set(rng, 100, digits) for _ in range(REPS)]
        t = [r[2] for r in run("aproksymacyjny", sets, 0.01)]
        rows.append((digits, *stats(t)))
        print(f"  fptas cyfry={digits}: {rows[-1][1]:.1f} ms", flush=True)
    save("fptas_cyfry", ["cyfry", "sredni_ms", "max_ms"], rows)


def seria_jakosc_tak():
    """Zbiory z gwarantowanym rownym podzialem: jak czesto FPTAS go znajduje."""
    rng = random.Random(301)
    rows = []
    for digits in [2, 4, 8, 16, 32]:
        sets = [tak_set(rng, 20, digits) for _ in range(30)]
        for eps in [1, 0.1, 0.01, 0.001]:
            res = run("aproksymacyjny", sets, eps)
            found = sum(1 for r in res if r[0])
            rel = [r[1] / sum(xs) for r, xs in zip(res, sets)]
            rows.append((digits, eps, len(sets), found, sum(rel) / len(rel), max(rel)))
            print(f"  jakosc cyfry={digits} eps={eps}: {found}/{len(sets)}", flush=True)
    save("jakosc_tak", ["cyfry", "eps", "zbiorow", "znaleziono_tak", "sredni_blad_wzgl", "max_blad_wzgl"], rows)


def seria_jakosc_losowe():
    """Zbiory losowe: porownanie roznicy FPTAS z optimum z algorytmu dokladnego."""
    rng = random.Random(302)
    sets = [rand_set(rng, 20, 12) for _ in range(30)]
    exact = run("dokladny", sets)
    rows = []
    for eps in [1, 0.5, 0.1, 0.01, 0.001]:
        res = run("aproksymacyjny", sets, eps)
        opt_hits = sum(1 for a, e in zip(res, exact) if a[1] == e[1])
        excess = [(a[1] - e[1]) / sum(xs) for a, e, xs in zip(res, exact, sets)]
        bound_ok = all((sum(xs) - e[1]) // 2 <= (1 + eps) * ((sum(xs) - a[1]) // 2)
                       for a, e, xs in zip(res, exact, sets))
        rows.append((eps, len(sets), opt_hits, sum(excess) / len(excess), max(excess), int(bound_ok)))
        print(f"  losowe eps={eps}: optimum w {opt_hits}/{len(sets)}", flush=True)
    save("jakosc_losowe", ["eps", "zbiorow", "rowne_optimum", "sredni_nadmiar_wzgl",
                           "max_nadmiar_wzgl", "gwarancja_spelniona"], rows)


SERIE = {
    "dokladny_n": seria_dokladny_n,
    "dokladny_cyfry": seria_dokladny_cyfry,
    "fptas_n": seria_fptas_n,
    "fptas_eps": seria_fptas_eps,
    "fptas_cyfry": seria_fptas_cyfry,
    "jakosc_tak": seria_jakosc_tak,
    "jakosc_losowe": seria_jakosc_losowe,
}


def main():
    names = sys.argv[1:] or list(SERIE)
    for name in names:
        print(f"seria {name}", flush=True)
        SERIE[name]()


if __name__ == "__main__":
    main()
