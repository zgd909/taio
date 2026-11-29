/*
 * Algorytm aproksymacyjny podzialu zbioru na dwa podzbiory o rownych sumach.
 *
 * Szukamy podzbioru S1 o sumie mozliwie bliskiej t = floor(S / 2), ale nie
 * wiekszej. Wtedy S2 to reszta, a roznica sum wynosi S - 2 * sum(S1).
 * Uzywamy schematu FPTAS dla problemu sumy podzbioru z przycinaniem list
 * (Cormen, Leiserson, Rivest, Stein, "Wprowadzenie do algorytmow",
 * rozdz. 35.5, APPROX-SUBSET-SUM):
 *
 *   L_0 = <0>
 *   L_i = przytnij(scal(L_{i-1}, L_{i-1} + x_i), delta), bez wartosci > t
 *
 * Przycinanie usuwa y, jesli poprzedni zachowany element z spelnia
 * z <= y <= z * (1 + delta). Bierzemy delta = 1/m, m = ceil(2n / eps),
 * wiec delta <= eps / (2n). Znaleziona suma z* spelnia OPT <= (1 + eps) z*.
 * Warunek przyciecia y <= z (1 + 1/m) sprawdzamy w liczbach calkowitych:
 * y * m <= z * (m + 1).
 *
 * Kazdy zachowany element pamieta, z ktorego elementu poprzedniej listy
 * powstal i czy dodano x_i. Pozwala to odtworzyc S1 od konca.
 *
 * Uzycie: aproksymacyjny.exe <plik_wejsciowy> <k> [eps]
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bignum.h"
#include "instance.h"
#include "output.h"
#include "timer.h"

#define DEFAULT_EPS 0.01
#define TOOK_BIT    0x80000000u  /* element powstal przez dodanie x_i */
#define MAX_LIST    0x7fffffffu

/* Tablica rosnaca: wartosci list (po L limbow) albo zapisy pochodzenia. */
typedef struct {
    void  *data;
    size_t len, cap, elem;
} vec_t;

static int vec_reserve(vec_t *v, size_t need)
{
    if (need > v->cap) {
        size_t cap = v->cap ? v->cap : 16;
        void *p;
        while (cap < need)
            cap *= 2;
        p = realloc(v->data, cap * v->elem);
        if (!p)
            return -1;
        v->data = p;
        v->cap = cap;
    }
    return 0;
}

static int fptas_partition(const set_t *s, double eps, unsigned char *side)
{
    int n = s->n, L = s->L, rc = -1;
    vec_t cur = {0}, nxt = {0}, par = {0};
    size_t *off = (size_t *)malloc((size_t)(n + 1) * sizeof(size_t));
    limb_t *tmp = (limb_t *)malloc((size_t)4 * L * sizeof(limb_t));
    limb_t *t, *bval, *last_m1, *cm;
    double md = ceil(2.0 * (n > 0 ? n : 1) / eps);
    uint32_t m;
    size_t j;

    if (!off || !tmp)
        goto done;
    if (md >= (double)BN_BASE) {
        fprintf(stderr, "Blad: eps jest za male dla n = %d\n", n);
        goto done;
    }
    m = (uint32_t)md;

    t = tmp;
    bval = tmp + L;
    last_m1 = tmp + 2 * L;
    cm = tmp + 3 * L;
    bn_half(t, s->sum, L);

    cur.elem = nxt.elem = (size_t)L * sizeof(limb_t);
    par.elem = sizeof(uint32_t);

    /* L_0 = <0> */
    if (vec_reserve(&cur, 1) != 0)
        goto done;
    bn_zero((limb_t *)cur.data, L);
    cur.len = 1;

    for (int i = 0; i < n; ++i) {
        const limb_t *x = SET_ELEM(s, i);
        size_t ia = 0, ib = 0;
        int bvalid = 0;

        off[i] = par.len;
        nxt.len = 0;

        /*
         * Scalanie dwoch list rosnacych: A = L_{i-1} oraz B = L_{i-1} + x_i.
         * Elementy B obliczamy na biezaco. B jest rosnaca, wiec pierwszy
         * element B wiekszy od t konczy B.
         */
        for (;;) {
            const limb_t *c;
            uint32_t rec;

            if (!bvalid && ib < cur.len) {
                bn_add(bval, (const limb_t *)cur.data + ib * L, x, L);
                if (bn_cmp(bval, t, L) > 0)
                    ib = cur.len;
                else
                    bvalid = 1;
            }
            if (ia < cur.len && (!bvalid || bn_cmp((const limb_t *)cur.data + ia * L, bval, L) <= 0)) {
                c = (const limb_t *)cur.data + ia * L;
                rec = (uint32_t)ia;
                ++ia;
            } else if (bvalid) {
                c = bval;
                rec = (uint32_t)ib | TOOK_BIT;
                ++ib;
                bvalid = 0;
            } else {
                break;
            }

            /* Przycinanie: zostawiamy c tylko gdy c > last * (1 + 1/m). */
            if (nxt.len > 0) {
                bn_mul_small(cm, c, m, L);
                if (bn_cmp(cm, last_m1, L) <= 0)
                    continue;
            }
            if (nxt.len >= MAX_LIST) {
                fprintf(stderr, "Blad: lista zbyt dluga\n");
                goto done;
            }
            if (vec_reserve(&nxt, nxt.len + 1) != 0 || vec_reserve(&par, par.len + 1) != 0) {
                fprintf(stderr, "Blad: brak pamieci\n");
                goto done;
            }
            bn_copy((limb_t *)nxt.data + nxt.len * L, c, L);
            ((uint32_t *)par.data)[par.len++] = rec;
            bn_mul_small(last_m1, c, m + 1, L);
            ++nxt.len;
        }

        {
            vec_t sw = cur;
            cur = nxt;
            nxt = sw;
        }
    }
    off[n] = par.len;

    /* Najwieksza wartosc to ostatni element L_n. Odtwarzamy S1 od konca. */
    j = cur.len - 1;
    for (int i = n - 1; i >= 0; --i) {
        uint32_t rec = ((const uint32_t *)par.data)[off[i] + j];
        side[i] = (rec & TOOK_BIT) ? 0 : 1;
        j = rec & ~TOOK_BIT;
    }
    rc = 0;

done:
    free(cur.data);
    free(nxt.data);
    free(par.data);
    free(off);
    free(tmp);
    return rc;
}

static void usage(void)
{
    fprintf(stderr,
            "Uzycie: aproksymacyjny.exe <plik_wejsciowy> <k> [eps]\n"
            "  plik_wejsciowy  plik .txt w formacie wspolnym (liczba zbiorow, potem zbiory)\n"
            "  k               liczba podzbiorow, ta wersja obsluguje tylko k = 2\n"
            "  eps             dokladnosc z przedzialu (0, 1], domyslnie %g\n"
            "Wynik trafia do pliku <plik_wejsciowy bez .txt>_output.txt\n",
            DEFAULT_EPS);
}

int main(int argc, char **argv)
{
    instance_t inst;
    char err[512], outname[4096];
    double eps = DEFAULT_EPS;
    FILE *out;
    int k;

    if (argc != 3 && argc != 4) {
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
    if (argc == 4) {
        char *end;
        eps = strtod(argv[3], &end);
        if (*argv[3] == '\0' || *end != '\0' || !(eps > 0.0 && eps <= 1.0)) {
            fprintf(stderr, "Blad: eps musi byc liczba z przedzialu (0, 1], podano '%s'\n", argv[3]);
            return 1;
        }
    }
    if (read_instance(argv[1], &inst, err, sizeof err) != 0) {
        fprintf(stderr, "Blad: %s\n", err);
        return 1;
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
        if (fptas_partition(s, eps, side) != 0)
            return 1;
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
    printf("Wynik zapisano w pliku %s (eps = %g)\n", outname, eps);
    free_instance(&inst);
    return 0;
}
