#include "output.h"

#include <stdlib.h>
#include <string.h>

void output_path(const char *input, char *out, size_t outlen)
{
    size_t len = strlen(input);

    if (len >= 4 && (strcmp(input + len - 4, ".txt") == 0 || strcmp(input + len - 4, ".TXT") == 0))
        len -= 4;
    snprintf(out, outlen, "%.*s_output.txt", (int)len, input);
}

void write_header(FILE *f, int count, int k)
{
    fprintf(f, "%d %d\n", count, k);
}

int parse_k(const char *arg, int *k)
{
    char *end;
    long v = strtol(arg, &end, 10);

    if (*arg == '\0' || *end != '\0' || v < 1 || v > 1000000)
        return -1;
    *k = (int)v;
    return 0;
}

/* Podzbior wyniku: indeksy elementow posortowane malejaco po wartosci. */
typedef struct {
    int    *idx;
    int     cnt;
    limb_t *sum;
} group_t;

/* qsort nie przekazuje kontekstu, wiec porownywany zbior trzymamy tutaj. */
static const set_t *g_set;

static int cmp_index_desc(const void *pa, const void *pb)
{
    int a = *(const int *)pa, b = *(const int *)pb;
    int c = bn_cmp(SET_ELEM(g_set, b), SET_ELEM(g_set, a), g_set->L);
    if (c != 0)
        return c;
    return (a > b) - (a < b);
}

/*
 * Porzadek leksykograficzny nierosnacy: porownujemy najwieksze elementy,
 * potem drugie co do wielkosci itd. Gdy jeden podzbior jest poczatkiem
 * drugiego, dluzszy jest wiekszy, wiec idzie pierwszy.
 */
static int cmp_group_desc(const void *pa, const void *pb)
{
    const group_t *a = (const group_t *)pa, *b = (const group_t *)pb;
    int m = a->cnt < b->cnt ? a->cnt : b->cnt;

    for (int t = 0; t < m; ++t) {
        int c = bn_cmp(SET_ELEM(g_set, a->idx[t]), SET_ELEM(g_set, b->idx[t]), g_set->L);
        if (c != 0)
            return -c;
    }
    return (b->cnt > a->cnt) - (b->cnt < a->cnt);
}

int write_set(FILE *f, const set_t *s, const unsigned char *side, int k, limb_t *diff)
{
    int L = s->L;
    group_t *g = (group_t *)calloc((size_t)k, sizeof(group_t));
    int *pool = (int *)malloc((size_t)(s->n > 0 ? s->n : 1) * sizeof(int));
    limb_t *sums = (limb_t *)calloc((size_t)k * (size_t)L, sizeof(limb_t));
    const limb_t *mx, *mn;
    int used = 0;

    if (!g || !pool || !sums) {
        free(g);
        free(pool);
        free(sums);
        return -1;
    }

    /* Zbior: suma i elementy w kolejnosci z pliku wejsciowego. */
    fputc('\n', f);
    bn_fprint(f, s->sum, L);
    for (int i = 0; i < s->n; ++i) {
        fputc(' ', f);
        bn_fprint(f, SET_ELEM(s, i), L);
    }
    fputc('\n', f);

    /* Rozdzielenie indeksow na podzbiory. */
    for (int j = 0; j < k; ++j) {
        g[j].idx = pool + used;
        g[j].sum = sums + (size_t)j * L;
        for (int i = 0; i < s->n; ++i) {
            if (side[i] == j) {
                g[j].idx[g[j].cnt++] = i;
                bn_add(g[j].sum, g[j].sum, SET_ELEM(s, i), L);
            }
        }
        used += g[j].cnt;
    }

    g_set = s;
    for (int j = 0; j < k; ++j)
        qsort(g[j].idx, (size_t)g[j].cnt, sizeof(int), cmp_index_desc);
    qsort(g, (size_t)k, sizeof(group_t), cmp_group_desc);

    mx = mn = g[0].sum;
    for (int j = 0; j < k; ++j) {
        bn_fprint(f, g[j].sum, L);
        for (int t = 0; t < g[j].cnt; ++t) {
            fputc(' ', f);
            bn_fprint(f, SET_ELEM(s, g[j].idx[t]), L);
        }
        fputc('\n', f);
        if (bn_cmp(g[j].sum, mx, L) > 0)
            mx = g[j].sum;
        if (bn_cmp(g[j].sum, mn, L) < 0)
            mn = g[j].sum;
    }

    bn_sub(diff, mx, mn, L);
    bn_fprint(f, diff, L);
    fputc('\n', f);

    free(g);
    free(pool);
    free(sums);
    return 0;
}
