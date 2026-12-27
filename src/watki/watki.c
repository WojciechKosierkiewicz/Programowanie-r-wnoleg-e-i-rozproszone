#include <pthread.h>
#include <stdlib.h>

#include "funkcje_testowe.h"
#include "narzedzia.h"
#include "obliczenia.h"
#include "znajdz_minimum.h"

struct Bariera {
    pthread_mutex_t blokada;
    pthread_cond_t warunek;
    size_t liczba_watkow;
    size_t oczekujacy;
    size_t runda;
};

typedef struct {
    pthread_t id;
    size_t numer;
    const Obliczenia *dane;
} Watek;

static void sprawdz(int blad)
{
    if (blad != 0)
        zakoncz_z_bledem("błąd synchronizacji wątków");
}

void czekaj_na_barierze(Bariera *bariera)
{
    if (bariera->liczba_watkow == 1)
        return;

    sprawdz(pthread_mutex_lock(&bariera->blokada));
    const size_t moja_runda = bariera->runda;
    bariera->oczekujacy++;
    if (bariera->oczekujacy == bariera->liczba_watkow) {
        bariera->oczekujacy = 0;
        bariera->runda++;
        sprawdz(pthread_cond_broadcast(&bariera->warunek));
    } else {
        /* Szybszy wątek może już czekać przy następnej barierze,
           zanim obudzony wątek odzyska blokadę. */
        while (bariera->runda == moja_runda)
            sprawdz(pthread_cond_wait(&bariera->warunek, &bariera->blokada));
    }
    sprawdz(pthread_mutex_unlock(&bariera->blokada));
}

static void *uruchom_watek(void *argument)
{
    const Watek *watek = argument;
    oblicz_kawalek(watek->dane, watek->numer);
    return NULL;
}

PrzebiegOptymalizacji znajdz_minimum(Zadanie zadanie, Wektor punkt)
{
    const size_t p = zadanie.liczba_procesorow;
    Bariera bariera = {
        .blokada = PTHREAD_MUTEX_INITIALIZER,
        .warunek = PTHREAD_COND_INITIALIZER,
        .liczba_watkow = p,
    };
    Watek *watkiArr = calloc(p, sizeof(Watek));
    Obliczenia dane = {
        .zadanie = zadanie,
        .punkt = punkt,
        .licznosciArr = calloc(policz_skladniki(zadanie), sizeof(atomic_size_t)),
        .sumyArr = calloc(p, sizeof(double)),
        .bariera = &bariera,
    };
    if (!watkiArr || !dane.licznosciArr || !dane.sumyArr)
        zakoncz_z_bledem("brak pamięci dla wątków");
    przygotuj_bufory(&dane);

    for (size_t i = 1; i < p; i++) {
        watkiArr[i].numer = i;
        watkiArr[i].dane = &dane;
        if (pthread_create(&watkiArr[i].id, NULL, uruchom_watek, &watkiArr[i]) != 0)
            zakoncz_z_bledem("nie udało się utworzyć wątku");
    }
    const PrzebiegOptymalizacji przebieg = oblicz_kawalek(&dane, 0);
    for (size_t i = 1; i < p; i++)
        sprawdz(pthread_join(watkiArr[i].id, NULL));

    sprawdz(pthread_cond_destroy(&bariera.warunek));
    sprawdz(pthread_mutex_destroy(&bariera.blokada));
    zwolnij_bufory(&dane);
    free(dane.licznosciArr);
    free(dane.sumyArr);
    free(watkiArr);
    return przebieg;
}
