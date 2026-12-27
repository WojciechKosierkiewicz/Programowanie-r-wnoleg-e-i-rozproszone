#include "wczytywanie.h"

#include <stdlib.h>

#include "narzedzia.h"
#include "ustawienia.h"

typedef enum {
    ARGUMENT_FUNKCJA = 1,
    ARGUMENT_WYMIAR = 2,
    ARGUMENT_LICZBA_PROCESOROW = 3
} NumerArgumentu;

/* Nazwa programu też się liczy jako argument. */
static const int ARGUMENTOW_BEZ_PROCESOROW = 3;
static const int ARGUMENTOW_Z_PROCESORAMI = 4;

static long wczytaj_liczbe_calkowita(const char *tekst)
{
    char *reszta_tekstu;
    const long liczba = strtol(tekst, &reszta_tekstu, 10);
    const bool nie_ma_liczby = reszta_tekstu == tekst;
    const bool cos_zostalo_po_liczbie = *reszta_tekstu != '\0';
    if (nie_ma_liczby || cos_zostalo_po_liczbie)
        zakoncz_z_bledem("argumenty muszą być liczbami całkowitymi");
    return liczba;
}

static FunkcjaTestowa wybierz_algorytm(const char *tekst)
{
    switch (wczytaj_liczbe_calkowita(tekst)) {
    case FUNKCJA_KWADRATOWA:  return FUNKCJA_KWADRATOWA;
    case FUNKCJA_ROSENBROCKA: return FUNKCJA_ROSENBROCKA;
    default: zakoncz_z_bledem("funkcja to 1 (kwadratowa) albo 4 (Rosenbrocka)");
    }
}

static size_t wczytaj_wymiar(const char *tekst, FunkcjaTestowa funkcja)
{
    const long wymiar = wczytaj_liczbe_calkowita(tekst);
    if (wymiar < (long)NAJMNIEJSZY_WYMIAR)
        zakoncz_z_bledem("wymiar musi wynosić co najmniej 4");
    if (funkcja == FUNKCJA_ROSENBROCKA && wymiar % 2 != 0)
        zakoncz_z_bledem("funkcja Rosenbrocka wymaga parzystego wymiaru");
    return (size_t)wymiar;
}

static size_t wczytaj_liczbe_procesorow(const char *tekst)
{
    const long liczba_procesorow = wczytaj_liczbe_calkowita(tekst);
    if (liczba_procesorow < 1)
        zakoncz_z_bledem("liczba procesorów musi wynosić co najmniej 1");
    return (size_t)liczba_procesorow;
}

Zadanie wczytaj_zadanie(int liczba_argumentow, char **argumentyArr)
{
    if (liczba_argumentow != ARGUMENTOW_BEZ_PROCESOROW && liczba_argumentow != ARGUMENTOW_Z_PROCESORAMI)
        zakoncz_z_bledem("użycie: program <funkcja: 1|4> <wymiar> [liczba procesorów]");

    const FunkcjaTestowa funkcja = wybierz_algorytm(argumentyArr[ARGUMENT_FUNKCJA]);
    Zadanie zadanie = {
        .funkcja = funkcja,
        .wymiar = wczytaj_wymiar(argumentyArr[ARGUMENT_WYMIAR], funkcja),
        .liczba_procesorow = 1,
    };
    if (liczba_argumentow == ARGUMENTOW_Z_PROCESORAMI)
        zadanie.liczba_procesorow = wczytaj_liczbe_procesorow(argumentyArr[ARGUMENT_LICZBA_PROCESOROW]);
    return zadanie;
}
