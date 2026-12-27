/*
 * Jedyna funkcja, którą musi napisać każda wersja (sekwencyjna, wątki, ...).
 *
 * Dostaje punkt startowy i przesuwa go do minimum. Mierzy czas samych obliczeń,
 * używając zadanie.liczba_procesorow wątków lub procesów.
 */
#ifndef ZNAJDZ_MINIMUM_H
#define ZNAJDZ_MINIMUM_H

#include "typy.h"

PrzebiegOptymalizacji znajdz_minimum(Zadanie zadanie, Wektor punkt);

#endif
