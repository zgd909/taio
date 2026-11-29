#ifndef INSTANCE_H
#define INSTANCE_H

#include <stddef.h>

#include "bignum.h"

/* Jeden zbior (multizbior) liczb naturalnych z pliku wejsciowego. */
typedef struct {
    int     n;    /* liczba elementow */
    int     L;    /* szerokosc kazdej liczby w limbach */
    limb_t *x;    /* n * L limbow, elementy w kolejnosci z pliku */
    limb_t *sum;  /* L limbow, suma wszystkich elementow */
} set_t;

typedef struct {
    int    count; /* liczba zbiorow */
    set_t *sets;
} instance_t;

#define SET_ELEM(s, i) ((s)->x + (size_t)(i) * (size_t)(s)->L)

/*
 * Wczytuje plik w formacie wspolnym dla zespolow:
 * pierwszy wiersz to liczba zbiorow, kazdy kolejny niepusty wiersz to jeden
 * zbior, liczby rozdzielone spacjami. Zwraca 0 albo -1 (opis bledu w err).
 */
int  read_instance(const char *path, instance_t *inst, char *err, size_t errlen);
void free_instance(instance_t *inst);

#endif
