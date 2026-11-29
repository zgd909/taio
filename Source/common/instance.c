#include "instance.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is_blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static int is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static int count_digits(long long v)
{
    int d = 1;
    while (v >= 10) {
        v /= 10;
        ++d;
    }
    return d;
}

/*
 * Szerokosc liczb zbioru. Jesli kazdy element ma najwyzej maxlen cyfr,
 * to suma n elementow jest < n * 10^maxlen, czyli ma najwyzej
 * maxlen + cyfry(n) cyfr. Dodatkowy limb zostawia zapas na pomnozenie
 * dowolnej liczby <= sumy przez czynnik <= 10^9 (przycinanie w FPTAS)
 * oraz na podwojenie sumy podzbioru (algorytm dokladny).
 */
static int set_width(int maxlen, int n)
{
    int digits = maxlen + count_digits(n);
    return (digits + BN_DIGITS - 1) / BN_DIGITS + 1;
}

static char *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    char *buf;
    long len;

    if (!f)
        return NULL;
    if (fseek(f, 0, SEEK_END) != 0 || (len = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    buf = (char *)malloc((size_t)len + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)len, f) != (size_t)len) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    buf[len] = '\0';
    *size = (size_t)len;
    return buf;
}

/* Zwraca nastepny wiersz [*start, *end) i przesuwa pos za znak konca wiersza. */
static int next_line(const char *buf, size_t size, size_t *pos, size_t *start, size_t *end)
{
    size_t p = *pos;

    if (p >= size)
        return 0;
    *start = p;
    while (p < size && buf[p] != '\n')
        ++p;
    *end = p;
    *pos = p < size ? p + 1 : p;
    return 1;
}

static int line_is_blank(const char *buf, size_t start, size_t end)
{
    for (size_t i = start; i < end; ++i)
        if (!is_blank(buf[i]))
            return 0;
    return 1;
}

/* Zamienia jeden wiersz z liczbami na zbior. */
static int parse_set(const char *buf, size_t start, size_t end, int lineno, set_t *s,
                     char *err, size_t errlen)
{
    int n = 0, maxlen = 1;
    size_t i;

    /* Pierwsze przejscie: sprawdzenie znakow, liczba elementow, najdluzsza liczba. */
    i = start;
    while (i < end) {
        size_t a, b;

        while (i < end && is_blank(buf[i]))
            ++i;
        if (i >= end)
            break;
        a = i;
        while (i < end && !is_blank(buf[i]))
            ++i;
        b = i;
        for (size_t j = a; j < b; ++j) {
            if (!is_digit(buf[j])) {
                snprintf(err, errlen, "wiersz %d: '%.*s' nie jest liczba naturalna",
                         lineno, (int)(b - a > 40 ? 40 : b - a), buf + a);
                return -1;
            }
        }
        while (a + 1 < b && buf[a] == '0')
            ++a;
        if ((int)(b - a) > maxlen)
            maxlen = (int)(b - a);
        ++n;
    }

    s->n = n;
    s->L = set_width(maxlen, n);
    s->x = (limb_t *)calloc((size_t)(n > 0 ? n : 1) * (size_t)s->L, sizeof(limb_t));
    s->sum = (limb_t *)calloc((size_t)s->L, sizeof(limb_t));
    if (!s->x || !s->sum) {
        snprintf(err, errlen, "wiersz %d: brak pamieci", lineno);
        return -1;
    }

    /* Drugie przejscie: wczytanie liczb i policzenie sumy. */
    i = start;
    for (int k = 0; k < n; ++k) {
        size_t a, b;

        while (is_blank(buf[i]))
            ++i;
        a = i;
        while (i < end && !is_blank(buf[i]))
            ++i;
        b = i;
        while (a + 1 < b && buf[a] == '0')
            ++a;
        bn_from_str(SET_ELEM(s, k), s->L, buf + a, (int)(b - a));
        bn_add(s->sum, s->sum, SET_ELEM(s, k), s->L);
    }
    return 0;
}

int read_instance(const char *path, instance_t *inst, char *err, size_t errlen)
{
    size_t size = 0, pos = 0, a, b;
    char *buf = read_file(path, &size);
    long long count = 0;
    int lineno = 0, have_count = 0, done = 0;

    inst->count = 0;
    inst->sets = NULL;
    if (!buf) {
        snprintf(err, errlen, "nie mozna odczytac pliku '%s'", path);
        return -1;
    }

    /* Pierwszy niepusty wiersz: liczba zbiorow. */
    while (next_line(buf, size, &pos, &a, &b)) {
        ++lineno;
        if (line_is_blank(buf, a, b))
            continue;
        while (a < b && is_blank(buf[a]))
            ++a;
        while (b > a && is_blank(buf[b - 1]))
            --b;
        for (size_t i = a; i < b; ++i) {
            if (!is_digit(buf[i]) || count > 100000000) {
                snprintf(err, errlen, "wiersz %d: niepoprawna liczba zbiorow", lineno);
                free(buf);
                return -1;
            }
            count = count * 10 + (buf[i] - '0');
        }
        have_count = 1;
        break;
    }
    if (!have_count) {
        snprintf(err, errlen, "plik '%s' jest pusty", path);
        free(buf);
        return -1;
    }

    inst->sets = (set_t *)calloc((size_t)(count > 0 ? count : 1), sizeof(set_t));
    if (!inst->sets) {
        snprintf(err, errlen, "brak pamieci");
        free(buf);
        return -1;
    }

    /* Kolejne niepuste wiersze: zbiory. */
    while (done < count && next_line(buf, size, &pos, &a, &b)) {
        ++lineno;
        if (line_is_blank(buf, a, b))
            continue;
        if (parse_set(buf, a, b, lineno, &inst->sets[done], err, errlen) != 0) {
            inst->count = done + 1;
            free_instance(inst);
            free(buf);
            return -1;
        }
        ++done;
    }
    inst->count = done;
    free(buf);

    if (done < count) {
        snprintf(err, errlen, "plik zapowiada %lld zbiorow, a zawiera %d", count, done);
        free_instance(inst);
        return -1;
    }
    return 0;
}

void free_instance(instance_t *inst)
{
    for (int i = 0; i < inst->count; ++i) {
        free(inst->sets[i].x);
        free(inst->sets[i].sum);
    }
    free(inst->sets);
    inst->sets = NULL;
    inst->count = 0;
}
