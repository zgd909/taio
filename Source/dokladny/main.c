/*
 * Algorytm dokladny podzialu zbioru na dwa podzbiory o rownych sumach.
 *
 * Przeglad zupelny: kazdy podzial zbioru {x_0, ..., x_{n-1}} na S1 i S2
 * odpowiada masce bitowej (bit i = 1 oznacza x_i w S1). Element x_{n-1}
 * zawsze trafia do S2, bo podzial (S1, S2) i podzial (S2, S1) maja te
 * sama roznice sum, wiec wystarczy 2^(n-1) masek. Dla kazdej maski
 * liczymy sume S1 i roznice |S - 2 * sum(S1)|, zapamietujemy najmniejsza.
 *
 * Zlozonosc pesymistyczna: 2^(n-1) masek, dla kazdej n - 1 dodawan liczb
 * o L limbach, razem O(2^n * n * L).
 *
 * Uzycie: dokladny.exe <plik_wejsciowy> <k>
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "bignum.h"
#include "instance.h"
#include "output.h"
#include "timer.h"

#define MAX_N 64
#define WARN_N 32

static int exact_partition(const set_t *s, unsigned char *side)
{
    int n = s->n, L = s->L;
    limb_t *buf = (limb_t *)malloc((size_t)4 * L * sizeof(limb_t));
    limb_t *sum1, *twice, *diff, *best;
    uint64_t count, best_mask = 0;

    if (!buf)
        return -1;
    sum1 = buf;
    twice = buf + L;
    diff = buf + 2 * L;
    best = buf + 3 * L;

    count = n > 0 ? (UINT64_C(1) << (n - 1)) : 1;
    for (uint64_t mask = 0; mask < count; ++mask) {
        bn_zero(sum1, L);
        for (int i = 0; i < n - 1; ++i)
            if ((mask >> i) & 1u)
                bn_add(sum1, sum1, SET_ELEM(s, i), L);

        /* diff = |S - 2 * sum(S1)| = |sum(S2) - sum(S1)| */
        bn_add(twice, sum1, sum1, L);
        if (bn_cmp(twice, s->sum, L) >= 0)
            bn_sub(diff, twice, s->sum, L);
        else
            bn_sub(diff, s->sum, twice, L);

        if (mask == 0 || bn_cmp(diff, best, L) < 0) {
            bn_copy(best, diff, L);
            best_mask = mask;
            if (bn_is_zero(best, L))
                break; /* lepszego podzialu nie ma */
        }
    }

    for (int i = 0; i < n - 1; ++i)
        side[i] = ((best_mask >> i) & 1u) ? 0 : 1;
    if (n > 0)
        side[n - 1] = 1;

    free(buf);
    return 0;
}

static void usage(void)
{
    fprintf(stderr,
            "Uzycie: dokladny.exe <plik_wejsciowy> <k>\n"
            "  plik_wejsciowy  plik .txt w formacie wspolnym (liczba zbiorow, potem zbiory)\n"
            "  k               liczba podzbiorow, ta wersja obsluguje tylko k = 2\n"
            "Wynik trafia do pliku <plik_wejsciowy bez .txt>_output.txt\n");
}

int main(int argc, char **argv)
{
    instance_t inst;
    char err[512], outname[4096];
    FILE *out;
    int k;

    if (argc != 3) {
        usage();
        return 1;
    }
    if (parse_k(argv[2], &k) != 0) {
        fprintf(stderr, "Blad: k musi byc liczba naturalna, podano '%s'\n", argv[2]);
        return 1;
    }
    if (k != 2) {
        fprintf(stderr, "Blad: ta wersja programu obsluguje tylko k = 2, podano k = %d\n", k);
        return 1;
    }
    if (read_instance(argv[1], &inst, err, sizeof err) != 0) {
        fprintf(stderr, "Blad: %s\n", err);
        return 1;
    }
    for (int i = 0; i < inst.count; ++i) {
        if (inst.sets[i].n > MAX_N) {
            fprintf(stderr, "Blad: zbior %d ma %d elementow, algorytm dokladny obsluguje najwyzej %d\n",
                    i + 1, inst.sets[i].n, MAX_N);
            free_instance(&inst);
            return 1;
        }
        if (inst.sets[i].n > WARN_N)
            fprintf(stderr, "Uwaga: zbior %d ma %d elementow, obliczenia moga trwac bardzo dlugo\n",
                    i + 1, inst.sets[i].n);
    }

    output_path(argv[1], outname, sizeof outname);
    out = fopen(outname, "w");
    if (!out) {
        fprintf(stderr, "Blad: nie mozna utworzyc pliku '%s'\n", outname);
        free_instance(&inst);
        return 1;
    }
    write_header(out, inst.count, k);

    for (int i = 0; i < inst.count; ++i) {
        const set_t *s = &inst.sets[i];
        unsigned char *side = (unsigned char *)malloc((size_t)(s->n > 0 ? s->n : 1));
        limb_t *diff = (limb_t *)malloc((size_t)s->L * sizeof(limb_t));
        double t0, t1;

        if (!side || !diff) {
            fprintf(stderr, "Blad: brak pamieci\n");
            return 1;
        }
        t0 = timer_now();
        if (exact_partition(s, side) != 0) {
            fprintf(stderr, "Blad: brak pamieci\n");
            return 1;
        }
        t1 = timer_now();
        if (write_set(out, s, side, k, diff) != 0) {
            fprintf(stderr, "Blad: brak pamieci\n");
            return 1;
        }

        printf("Zbior %d: n = %d, %s, roznica = ", i + 1, s->n, bn_is_zero(diff, s->L) ? "TAK" : "NIE");
        bn_fprint(stdout, diff, s->L);
        printf(", czas = %.3f ms\n", (t1 - t0) * 1000.0);

        free(side);
        free(diff);
    }

    fclose(out);
    printf("Wynik zapisano w pliku %s\n", outname);
    free_instance(&inst);
    return 0;
}
