#include "kroki_algorytmu.h"

#include <math.h>
#include <stdint.h>

#include "funkcje_testowe.h"
#include "narzedzia.h"
#include "ustawienia.h"

size_t policz_rozmiar_minibatcha(Zadanie zadanie)
{
    return (size_t)ceil(UDZIAL_MINIBATCHA * (double)policz_skladniki(zadanie));
}

double policz_skale_gradientu(Zadanie zadanie)
{
    return (double)policz_skladniki(zadanie) / (double)policz_rozmiar_minibatcha(zadanie);
}

/* Generator splitmix64: miesza bity numeru losowania. Zwykły generator liczy
   każdą liczbę z poprzedniej, więc nie dałoby się go podzielić między wątki. */
static uint64_t wylosuj_liczbe(uint64_t numer_losowania)
{
    uint64_t bity = ZIARNO_LOSOWANIA + numer_losowania * 0x9e3779b97f4a7c15ULL;
    bity = (bity ^ (bity >> 30)) * 0xbf58476d1ce4e5b9ULL;
    bity = (bity ^ (bity >> 27)) * 0x94d049bb133111ebULL;
    return bity ^ (bity >> 31);
}

void wylosuj_minibatch(Minibatch minibatch, Zakres zakres, size_t liczba_skladnikow,
                       size_t numer_iteracji)
{
    const uint64_t pierwsze_losowanie = (uint64_t)numer_iteracji * minibatch.rozmiar;
    for (size_t i = zakres.poczatek; i < zakres.koniec; i++)
        minibatch.skladnikiArr[i].numer = (size_t)(wylosuj_liczbe(pierwsze_losowanie + i) % liczba_skladnikow);
}

void wyzeruj_wektor(Wektor wektor, Zakres zakres)
{
    for (size_t i = zakres.poczatek; i < zakres.koniec; i++)
        wektor.wartosciArr[i] = 0.0;
}

void dodaj_gradient_minibatcha(FunkcjaTestowa funkcja, WektorDoOdczytu punkt,
                               Minibatch minibatch, Zakres zakres, Wektor gradient)
{
    for (size_t i = zakres.poczatek; i < zakres.koniec; i++)
        dodaj_gradient_skladnika(funkcja, punkt, minibatch.skladnikiArr[i], gradient);
}

void zaktualizuj_predkosc(Wektor predkosc, WektorDoOdczytu gradient,
                          double skala_gradientu, Zakres zakres)
{
    for (size_t i = zakres.poczatek; i < zakres.koniec; i++)
        predkosc.wartosciArr[i] = PED * predkosc.wartosciArr[i]
                                - KROK_UCZENIA * skala_gradientu * gradient.wartosciArr[i];
}

void przesun_punkt(Wektor punkt, WektorDoOdczytu predkosc, Zakres zakres)
{
    for (size_t i = zakres.poczatek; i < zakres.koniec; i++)
        punkt.wartosciArr[i] += predkosc.wartosciArr[i];
}

double suma_kwadratow(WektorDoOdczytu wektor, Zakres zakres)
{
    double suma = 0.0;
    for (size_t i = zakres.poczatek; i < zakres.koniec; i++)
        suma += kwadrat(wektor.wartosciArr[i]);
    return suma;
}

bool czy_liczyc_dalej(double dlugosc_kroku, size_t liczba_iteracji)
{
    return dlugosc_kroku >= DOKLADNOSC && liczba_iteracji < LIMIT_ITERACJI;
}
