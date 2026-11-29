"""Wykresy i tabele do raportu na podstawie dev/wyniki/*.csv.

    python plots.py

Wykresy (PDF) trafiaja do dev/raport/fig/, tabele i liczby uzyte w tekscie
do dev/raport/gen/.
"""

import csv
import math
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
RES = os.path.join(HERE, "wyniki")
FIG = os.path.join(HERE, "raport", "fig")
GEN = os.path.join(HERE, "raport", "gen")

plt.rcParams.update({
    "font.size": 10,
    "axes.grid": True,
    "grid.alpha": 0.3,
    "figure.figsize": (5.6, 3.4),
    "savefig.bbox": "tight",
})
C_MAIN = "#1f5fa8"
C_REF = "#c0392b"


def load(name):
    with open(os.path.join(RES, name + ".csv")) as f:
        rows = list(csv.DictReader(f))
    return {k: np.array([float(r[k]) for r in rows]) for k in rows[0]}


def fit_loglog(x, y):
    """Dopasowanie y = c * x^a metoda najmniejszych kwadratow w skali log."""
    a, logc = np.polyfit(np.log(x), np.log(y), 1)
    return a, math.exp(logc)


def pl(x):
    return f"{x:.2f}".replace(".", "{,}")


def plot_dokladny_n(macros):
    d = load("dokladny_n")
    n, t = d["n"], d["sredni_ms"]
    mask = t > 1.0  # male czasy sa zaszumione
    model = n * 2.0 ** n
    c = np.exp(np.mean(np.log(t[mask] / model[mask])))
    plt.figure()
    plt.semilogy(n, t, "o-", color=C_MAIN, label="pomiar (średnia z 3 zbiorów)")
    plt.semilogy(n, c * model, "--", color=C_REF, label=r"$c \cdot n \cdot 2^n$")
    plt.xlabel("liczba elementów $n$")
    plt.ylabel("czas [ms]")
    plt.legend()
    plt.savefig(os.path.join(FIG, "dokladny_n.pdf"))
    plt.close()
    # Iloraz kolejnych czasow dla duzych n, powinien byc bliski 2.
    big = np.where(t > 10)[0]
    ratios = t[big[1:]] / t[big[:-1]] if len(big) > 1 else np.array([2.0])
    macros["dokladnyIloraz"] = pl(float(np.mean(ratios)))
    macros["dokladnyMaxN"] = str(int(n[-1]))
    macros["dokladnyMaxT"] = pl(float(t[-1] / 1000.0))


def plot_dokladny_cyfry(macros):
    d = load("dokladny_cyfry")
    x, t = d["cyfry"], d["sredni_ms"]
    L = np.ceil((x + 2) / 9) + 1
    plt.figure()
    plt.plot(L, t, "o-", color=C_MAIN, label="pomiar, $n = 20$")
    k = np.polyfit(L, t, 1)
    plt.plot(L, np.polyval(k, L), "--", color=C_REF, label="dopasowanie liniowe")
    for xi, Li, ti in zip(x, L, t):
        if xi < 40:
            continue  # male L leza zbyt blisko siebie
        plt.annotate(f"{int(xi)} cyfr", (Li, ti), textcoords="offset points", xytext=(4, -10), fontsize=7)
    plt.xlabel("szerokość liczb $L$ (limby po 9 cyfr)")
    plt.ylabel("czas [ms]")
    plt.legend()
    plt.savefig(os.path.join(FIG, "dokladny_cyfry.pdf"))
    plt.close()


def plot_fptas_n(macros):
    d = load("fptas_n")
    n, t = d["n"], d["sredni_ms"]
    big = n >= 100  # dla malych n poczatkowe listy sa ograniczone przez 2^i
    a, c = fit_loglog(n[big], t[big])
    plt.figure()
    plt.loglog(n, t, "o-", color=C_MAIN, label=r"pomiar, 20 cyfr, $\varepsilon = 0{,}01$")
    plt.loglog(n[big], c * n[big] ** a, "--", color=C_REF,
               label=rf"dopasowanie $c \cdot n^{{{a:.2f}}}$ dla $n \geq 100$")
    plt.xlabel("liczba elementów $n$")
    plt.ylabel("czas [ms]")
    plt.legend()
    plt.savefig(os.path.join(FIG, "fptas_n.pdf"))
    plt.close()
    macros["fptasWykN"] = pl(a)
    macros["fptasMaxN"] = str(int(n[-1]))
    macros["fptasMaxT"] = pl(float(t[-1] / 1000.0))


def plot_fptas_eps(macros):
    d = load("fptas_eps")
    e, t = d["eps"], d["sredni_ms"]
    inv = 1.0 / e
    a, c = fit_loglog(inv[inv >= 10], t[inv >= 10])
    plt.figure()
    plt.loglog(inv, t, "o-", color=C_MAIN, label="pomiar, $n = 100$, 20 cyfr")
    plt.loglog(inv, c * inv ** a, "--", color=C_REF, label=rf"dopasowanie $c \cdot (1/\varepsilon)^{{{a:.2f}}}$")
    plt.xlabel(r"$1/\varepsilon$")
    plt.ylabel("czas [ms]")
    plt.legend()
    plt.savefig(os.path.join(FIG, "fptas_eps.pdf"))
    plt.close()
    macros["fptasWykEps"] = pl(a)


def plot_fptas_cyfry(macros):
    d = load("fptas_cyfry")
    x, t = d["cyfry"], d["sredni_ms"]
    a, c = fit_loglog(x[x >= 20], t[x >= 20])
    plt.figure()
    plt.loglog(x, t, "o-", color=C_MAIN, label=r"pomiar, $n = 100$, $\varepsilon = 0{,}01$")
    xs = x[x >= 20]
    plt.loglog(xs, c * xs ** a, "--", color=C_REF, label=rf"dopasowanie $c \cdot D^{{{a:.2f}}}$")
    plt.xlabel("liczba cyfr elementów $D$")
    plt.ylabel("czas [ms]")
    plt.legend()
    plt.savefig(os.path.join(FIG, "fptas_cyfry.pdf"))
    plt.close()
    macros["fptasWykCyfry"] = pl(a)


def fmt_eps(e):
    return f"{e:g}".replace(".", "{,}")


def fmt_pct(v):
    if v == 0:
        return "0"
    if v < 1e-4:
        exp = int(math.floor(math.log10(v * 100)))
        return f"${v * 100 / 10 ** exp:.1f} \\cdot 10^{{{exp}}}$".replace(".", "{,}")
    return f"{v * 100:.3f}".replace(".", "{,}")


def table_jakosc_tak():
    d = load("jakosc_tak")
    lines = [r"\begin{tabular}{rrrrr}", r"\toprule",
             r"cyfry & $\varepsilon$ & znaleziono TAK & średni $\Delta/S$ [\%] & maks. $\Delta/S$ [\%] \\",
             r"\midrule"]
    prev = None
    for i in range(len(d["cyfry"])):
        dig = int(d["cyfry"][i])
        if prev is not None and dig != prev:
            lines.append(r"\midrule")
        prev = dig
        lines.append(f"{dig} & {fmt_eps(d['eps'][i])} & {int(d['znaleziono_tak'][i])}/{int(d['zbiorow'][i])}"
                     f" & {fmt_pct(d['sredni_blad_wzgl'][i])} & {fmt_pct(d['max_blad_wzgl'][i])} \\\\")
    lines += [r"\bottomrule", r"\end{tabular}"]
    with open(os.path.join(GEN, "jakosc_tak.tex"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


def table_jakosc_losowe():
    d = load("jakosc_losowe")
    lines = [r"\begin{tabular}{rrrrc}", r"\toprule",
             r"$\varepsilon$ & równe optimum & średni nadmiar [\%] & maks. nadmiar [\%] & gwarancja \\",
             r"\midrule"]
    for i in range(len(d["eps"])):
        lines.append(f"{fmt_eps(d['eps'][i])} & {int(d['rowne_optimum'][i])}/{int(d['zbiorow'][i])}"
                     f" & {fmt_pct(d['sredni_nadmiar_wzgl'][i])} & {fmt_pct(d['max_nadmiar_wzgl'][i])}"
                     f" & {'tak' if d['gwarancja_spelniona'][i] else 'nie'} \\\\")
    lines += [r"\bottomrule", r"\end{tabular}"]
    with open(os.path.join(GEN, "jakosc_losowe.tex"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


def table_times(name, key, label, fmt_key=lambda v: f"{int(v)}"):
    d = load(name)
    lines = [r"\begin{tabular}{rrr}", r"\toprule", f"{label} & średnio [ms] & maks. [ms] \\\\", r"\midrule"]
    for i in range(len(d[key])):
        lines.append(f"{fmt_key(d[key][i])} & {d['sredni_ms'][i]:.3f} & {d['max_ms'][i]:.3f} \\\\".replace(".", "{,}"))
    lines += [r"\bottomrule", r"\end{tabular}"]
    with open(os.path.join(GEN, name + ".tex"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


def main():
    os.makedirs(FIG, exist_ok=True)
    os.makedirs(GEN, exist_ok=True)
    macros = {}
    plot_dokladny_n(macros)
    plot_dokladny_cyfry(macros)
    plot_fptas_n(macros)
    plot_fptas_eps(macros)
    plot_fptas_cyfry(macros)
    table_jakosc_tak()
    table_jakosc_losowe()
    table_times("dokladny_n", "n", "$n$")
    table_times("fptas_n", "n", "$n$")
    table_times("fptas_eps", "eps", r"$\varepsilon$", fmt_eps)
    with open(os.path.join(GEN, "liczby.tex"), "w", encoding="utf-8") as f:
        for k, v in sorted(macros.items()):
            f.write(f"\\newcommand{{\\{k}}}{{{v}}}\n")
    print("gotowe")


if __name__ == "__main__":
    main()
