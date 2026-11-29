#ifndef BIGNUM_H
#define BIGNUM_H

/*
 * Liczby naturalne dowolnej wielkosci.
 *
 * Liczba to tablica L "cyfr" (limbow) w systemie o podstawie 10^9,
 * zapisana od najmlodszej: a[0] to 9 najmniej znaczacych cyfr dziesietnych.
 * Wszystkie liczby jednego zbioru maja te sama szerokosc L, dobrana tak,
 * zeby zmiescila sie suma calego zbioru pomnozona przez liczbe < 10^9
 * (patrz set_width w instance.c). Dzieki temu nie ma realokacji, a kazda
 * operacja kosztuje O(L).
 */

#include <stdint.h>
#include <stdio.h>

#define BN_BASE   1000000000u
#define BN_DIGITS 9

typedef uint32_t limb_t;

void bn_zero(limb_t *a, int L);
void bn_copy(limb_t *r, const limb_t *a, int L);
int  bn_is_zero(const limb_t *a, int L);

/* Wczytuje len cyfr dziesietnych z s. Zwraca 0 albo -1, gdy liczba nie miesci sie w L. */
int  bn_from_str(limb_t *r, int L, const char *s, int len);

/* Zwraca -1, 0 lub 1 zaleznie od tego, czy a < b, a == b, a > b. */
int  bn_cmp(const limb_t *a, const limb_t *b, int L);

/* r = a + b (r moze byc tym samym co a lub b). */
void bn_add(limb_t *r, const limb_t *a, const limb_t *b, int L);

/* r = a - b, wymaga a >= b (r moze byc tym samym co a lub b). */
void bn_sub(limb_t *r, const limb_t *a, const limb_t *b, int L);

/* r = floor(a / 2). */
void bn_half(limb_t *r, const limb_t *a, int L);

/* r = a * m, gdzie m <= 10^9. */
void bn_mul_small(limb_t *r, const limb_t *a, uint32_t m, int L);

/* Wypisuje liczbe dziesietnie, bez zer wiodacych. */
void bn_fprint(FILE *f, const limb_t *a, int L);

#endif
