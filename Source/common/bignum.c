#include "bignum.h"

#include <string.h>

void bn_zero(limb_t *a, int L)
{
    memset(a, 0, (size_t)L * sizeof(limb_t));
}

void bn_copy(limb_t *r, const limb_t *a, int L)
{
    if (r != a)
        memcpy(r, a, (size_t)L * sizeof(limb_t));
}

int bn_is_zero(const limb_t *a, int L)
{
    for (int i = 0; i < L; ++i)
        if (a[i] != 0)
            return 0;
    return 1;
}

int bn_from_str(limb_t *r, int L, const char *s, int len)
{
    int idx = 0;

    bn_zero(r, L);
    /* Kawalki po 9 cyfr, od konca napisu. */
    for (int end = len; end > 0; end -= BN_DIGITS) {
        int start = end - BN_DIGITS;
        limb_t v = 0;

        if (start < 0)
            start = 0;
        for (int i = start; i < end; ++i)
            v = v * 10u + (limb_t)(s[i] - '0');
        if (idx >= L) {
            if (v != 0)
                return -1;
            continue;
        }
        r[idx++] = v;
    }
    return 0;
}

int bn_cmp(const limb_t *a, const limb_t *b, int L)
{
    for (int i = L - 1; i >= 0; --i) {
        if (a[i] != b[i])
            return a[i] < b[i] ? -1 : 1;
    }
    return 0;
}

void bn_add(limb_t *r, const limb_t *a, const limb_t *b, int L)
{
    limb_t carry = 0;

    for (int i = 0; i < L; ++i) {
        /* a[i] + b[i] + 1 < 2 * 10^9 + 1, miesci sie w uint32. */
        limb_t s = a[i] + b[i] + carry;
        if (s >= BN_BASE) {
            s -= BN_BASE;
            carry = 1;
        } else {
            carry = 0;
        }
        r[i] = s;
    }
}

void bn_sub(limb_t *r, const limb_t *a, const limb_t *b, int L)
{
    limb_t borrow = 0;

    for (int i = 0; i < L; ++i) {
        limb_t bb = b[i] + borrow;
        if (a[i] >= bb) {
            r[i] = a[i] - bb;
            borrow = 0;
        } else {
            r[i] = a[i] + BN_BASE - bb;
            borrow = 1;
        }
    }
}

void bn_half(limb_t *r, const limb_t *a, int L)
{
    uint64_t rem = 0;

    for (int i = L - 1; i >= 0; --i) {
        uint64_t cur = (uint64_t)a[i] + rem * BN_BASE;
        r[i] = (limb_t)(cur / 2);
        rem = cur % 2;
    }
}

void bn_mul_small(limb_t *r, const limb_t *a, uint32_t m, int L)
{
    uint64_t carry = 0;

    for (int i = 0; i < L; ++i) {
        /* a[i] < 10^9, m <= 10^9, wiec cur < 10^18 + 10^9. */
        uint64_t cur = (uint64_t)a[i] * m + carry;
        r[i] = (limb_t)(cur % BN_BASE);
        carry = cur / BN_BASE;
    }
}

void bn_fprint(FILE *f, const limb_t *a, int L)
{
    int top = L - 1;

    while (top > 0 && a[top] == 0)
        --top;
    /* Najstarszy niezerowy kawalek bez zer wiodacych, reszta zawsze 9 cyfr. */
    fprintf(f, "%u", (unsigned)a[top]);
    for (int i = top - 1; i >= 0; --i)
        fprintf(f, "%09u", (unsigned)a[i]);
}
