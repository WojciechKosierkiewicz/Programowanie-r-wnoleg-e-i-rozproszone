#ifndef OBLICZENIA_H
#define OBLICZENIA_H

#include <stdatomic.h>

#include "typy.h"

/* Wątki i procesy mają różne bariery, ale czekają w tych samych miejscach. */
typedef struct Bariera Bariera;
void czekaj_na_barierze(Bariera *bariera);

typedef struct {
    Zadanie zadanie;
    Wektor punkt;
    atomic_size_t *licznosciArr;
    double *sumyArr;
    Bariera *bariera;
    Minibatch minibatch;
    Wektor gradient;
    Wektor predkosc;
} Obliczenia;

void przygotuj_bufory(Obliczenia *dane);
void zwolnij_bufory(Obliczenia *dane);
PrzebiegOptymalizacji oblicz_kawalek(const Obliczenia *dane, size_t numer);

#endif
