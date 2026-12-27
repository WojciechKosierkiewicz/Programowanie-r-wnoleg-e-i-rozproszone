/* Drobiazgi przydatne wszędzie: pamięć, zakresy, zegar, błędy. */
#ifndef NARZEDZIA_H
#define NARZEDZIA_H

#include "typy.h"

_Noreturn void zakoncz_z_bledem(const char *komunikat);

Wektor utworz_wektor_zerowy(size_t dlugosc);
Minibatch utworz_minibatch(size_t rozmiar);
WektorDoOdczytu tylko_do_odczytu(Wektor wektor);

Zakres caly_zakres(size_t dlugosc);

/* Dzieli całość na prawie równe kawałki i zwraca jeden z nich (numery od 0).
   Dla wersji równoległych: jeden kawałek na jeden wątek lub proces. */
Zakres wydziel_kawalek(Zakres calosc, size_t numer_kawalka, size_t liczba_kawalkow);

double kwadrat(double liczba);
double odczytaj_zegar_w_sekundach(void);

#endif
