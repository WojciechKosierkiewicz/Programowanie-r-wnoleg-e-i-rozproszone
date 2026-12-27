/* Sprawdza poprawność wyniku i wypisuje raport jako JSON. */
#ifndef RAPORT_H
#define RAPORT_H

#include "typy.h"

RaportJson przygotuj_raport(Zadanie zadanie, WektorDoOdczytu punkt,
                            PrzebiegOptymalizacji przebieg);
void wypisz_raport(RaportJson raport);

#endif
