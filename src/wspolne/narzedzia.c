#include "narzedzia.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

_Noreturn void zakoncz_z_bledem(const char *komunikat)
{
    fprintf(stderr, "Błąd: %s\n", komunikat);
    exit(EXIT_FAILURE);
}

Wektor utworz_wektor_zerowy(size_t dlugosc)
{
    Wektor wektor = {.wartosciArr = calloc(dlugosc, sizeof(double)), .dlugosc = dlugosc};
    if (wektor.wartosciArr == NULL)
        zakoncz_z_bledem("brak pamięci na wektor");
    return wektor;
}

Minibatch utworz_minibatch(size_t rozmiar)
{
    Minibatch minibatch = {.skladnikiArr = calloc(rozmiar, sizeof(Skladnik)), .rozmiar = rozmiar};
    if (minibatch.skladnikiArr == NULL)
        zakoncz_z_bledem("brak pamięci na minibatch");
    return minibatch;
}

WektorDoOdczytu tylko_do_odczytu(Wektor wektor)
{
    return (WektorDoOdczytu){.wartosciArr = wektor.wartosciArr, .dlugosc = wektor.dlugosc};
}

Zakres caly_zakres(size_t dlugosc)
{
    return (Zakres){.poczatek = 0, .koniec = dlugosc};
}

Zakres wydziel_kawalek(Zakres calosc, size_t numer_kawalka, size_t liczba_kawalkow)
{
    const size_t dlugosc = calosc.koniec - calosc.poczatek;
    return (Zakres){
        .poczatek = calosc.poczatek + dlugosc * numer_kawalka / liczba_kawalkow,
        .koniec = calosc.poczatek + dlugosc * (numer_kawalka + 1) / liczba_kawalkow,
    };
}

double kwadrat(double liczba)
{
    return liczba * liczba;
}

double odczytaj_zegar_w_sekundach(void)
{
    struct timespec czas;
    clock_gettime(CLOCK_MONOTONIC, &czas);
    return (double)czas.tv_sec + (double)czas.tv_nsec * 1e-9;
}
