/*
 * Stałe algorytmu. Tego NIE badamy: w projekcie zmieniamy wymiar n i liczbę
 * procesorów p, a te wartości mają być takie same we wszystkich wersjach,
 * bo inaczej porównywanie ich czasów nie ma sensu.
 */
#ifndef USTAWIENIA_H
#define USTAWIENIA_H

#include <stddef.h>
#include <stdint.h>

static const double KROK_UCZENIA = 2e-5; /* przy 5e-5 funkcja Rosenbrocka się rozbiega */
static const double PED = 0.9;
static const double UDZIAL_MINIBATCHA = 0.25; /* jaką część składników losujemy */
static const double DOKLADNOSC = 1e-8;
static const size_t LIMIT_ITERACJI = 1000000;
static const uint64_t ZIARNO_LOSOWANIA = 88172645463325252ULL;
static const size_t NAJMNIEJSZY_WYMIAR = 4;

#endif
