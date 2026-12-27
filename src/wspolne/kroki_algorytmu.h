/*
 * Klocki, z których składa się jedna iteracja. Każda wersja układa z nich
 * własne znajdz_minimum. Klocek robi tylko swój Zakres, więc wersja
 * sekwencyjna podaje całość, a równoległa daje każdemu wątkowi kawałek.
 */
#ifndef KROKI_ALGORYTMU_H
#define KROKI_ALGORYTMU_H

#include "typy.h"

size_t policz_rozmiar_minibatcha(Zadanie zadanie);

/* Minibatch to tylko część sumy, więc jego gradient trzeba powiększyć,
   żeby przybliżał gradient całej funkcji. */
double policz_skale_gradientu(Zadanie zadanie);

/* Każda pozycja minibatcha zależy tylko od numeru iteracji i swojego miejsca.
   Dlatego wątki mogą losować swoje kawałki niezależnie, a cały minibatch
   wychodzi taki sam dla każdej liczby procesorów. */
void wylosuj_minibatch(Minibatch minibatch, Zakres zakres, size_t liczba_skladnikow,
                       size_t numer_iteracji);

void wyzeruj_wektor(Wektor wektor, Zakres zakres);

/* Różne składniki mogą zmieniać tę samą współrzędną gradientu, więc wątki
   nie mogą tu bez synchronizacji pisać do wspólnego wektora. */
void dodaj_gradient_minibatcha(FunkcjaTestowa funkcja, WektorDoOdczytu punkt,
                               Minibatch minibatch, Zakres zakres, Wektor gradient);

void zaktualizuj_predkosc(Wektor predkosc, WektorDoOdczytu gradient,
                          double skala_gradientu, Zakres zakres);

void przesun_punkt(Wektor punkt, WektorDoOdczytu predkosc, Zakres zakres);

double suma_kwadratow(WektorDoOdczytu wektor, Zakres zakres);

/* Kryterium Cauchy'ego: stajemy, gdy ||x_nowy - x_stary|| jest już małe.
   Ta różnica to dokładnie prędkość. */
bool czy_liczyc_dalej(double dlugosc_kroku, size_t liczba_iteracji);

#endif
