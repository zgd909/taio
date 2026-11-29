#ifndef OUTPUT_H
#define OUTPUT_H

#include <stddef.h>
#include <stdio.h>

#include "instance.h"

/* Nazwa pliku wynikowego: koncowka ".txt" zamieniona na "_output.txt". */
void output_path(const char *input, char *out, size_t outlen);

/* Pierwsza linia pliku wynikowego: liczba zbiorow i liczba podzbiorow. */
void write_header(FILE *f, int count, int k);

/*
 * Zapisuje jeden zbior i jego podzial na k podzbiorow (side[i] to numer
 * podzbioru elementu i, od 0 do k-1). Blok zaczyna sie pusta linia.
 * Elementy w podzbiorze sa malejaco, podzbiory leksykograficznie
 * nierosnaco. W diff (L limbow) zwraca roznice najwiekszej i najmniejszej
 * sumy podzbioru.
 */
int  write_set(FILE *f, const set_t *s, const unsigned char *side, int k, limb_t *diff);

/* Wspolne sprawdzenie argumentu k. Zwraca 0, gdy k jest poprawne. */
int  parse_k(const char *arg, int *k);

#endif
