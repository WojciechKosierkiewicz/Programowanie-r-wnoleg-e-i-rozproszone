#include "obliczenia.h"

#include <math.h>
#include <stdlib.h>

#include "funkcje_testowe.h"
#include "kroki_algorytmu.h"
#include "narzedzia.h"

void przygotuj_bufory(Obliczenia *dane)
{
    dane->minibatch = utworz_minibatch(policz_rozmiar_minibatcha(dane->zadanie));
    dane->gradient = utworz_wektor_zerowy(dane->zadanie.wymiar);
    dane->predkosc = utworz_wektor_zerowy(dane->zadanie.wymiar);
    const size_t liczba_skladnikow = policz_skladniki(dane->zadanie);
    for (size_t i = 0; i < liczba_skladnikow; i++)
        atomic_init(&dane->licznosciArr[i], 0);
}

void zwolnij_bufory(Obliczenia *dane)
{
    free(dane->minibatch.skladnikiArr);
    free(dane->gradient.wartosciArr);
    free(dane->predkosc.wartosciArr);
}

static size_t liczba_trafien(const Obliczenia *dane, size_t i)
{
    if (i >= policz_skladniki(dane->zadanie))
        return 0;
    return atomic_load_explicit(&dane->licznosciArr[i], memory_order_relaxed);
}

static void policz_gradient_kwadratowej(const Obliczenia *dane, Zakres zakres)
{
    /* Współrzędna i występuje w składnikach i, i-1 oraz i-2.
       Na granicy kawałków wystarczy odczytać liczniki sąsiada. */
    size_t poprzedni = zakres.poczatek >= 1 ? liczba_trafien(dane, zakres.poczatek - 1) : 0;
    size_t przedpoprzedni = zakres.poczatek >= 2 ? liczba_trafien(dane, zakres.poczatek - 2) : 0;
    for (size_t i = zakres.poczatek; i < zakres.koniec; i++) {
        const size_t obecny = liczba_trafien(dane, i);
        const double waga = 2.0 * obecny + 200.0 * (poprzedni + przedpoprzedni);
        dane->gradient.wartosciArr[i] = waga * dane->punkt.wartosciArr[i];
        przedpoprzedni = poprzedni;
        poprzedni = obecny;
    }
}

static void policz_gradient_rosenbrocka(const Obliczenia *dane, Zakres pary)
{
    const WektorDoOdczytu punkt = tylko_do_odczytu(dane->punkt);
    wyzeruj_wektor(dane->gradient, (Zakres){2 * pary.poczatek, 2 * pary.koniec});
    for (size_t i = pary.poczatek; i < pary.koniec; i++) {
        const size_t ile = liczba_trafien(dane, i);
        for (size_t k = 0; k < ile; k++)
            dodaj_gradient_skladnika(FUNKCJA_ROSENBROCKA, punkt, (Skladnik){i}, dane->gradient);
    }
}

PrzebiegOptymalizacji oblicz_kawalek(const Obliczenia *dane, size_t numer)
{
    const Zadanie zadanie = dane->zadanie;
    const size_t p = zadanie.liczba_procesorow;
    const size_t liczba_skladnikow = policz_skladniki(zadanie);
    const double skala = policz_skale_gradientu(zadanie);
    const Zakres losowania = wydziel_kawalek(caly_zakres(dane->minibatch.rozmiar), numer, p);
    const Zakres skladniki = wydziel_kawalek(caly_zakres(liczba_skladnikow), numer, p);
    const Zakres wspolrzedne = zadanie.funkcja == FUNKCJA_ROSENBROCKA
        ? (Zakres){2 * skladniki.poczatek, 2 * skladniki.koniec}
        : wydziel_kawalek(caly_zakres(zadanie.wymiar), numer, p);

    size_t iteracje = 0;
    double dlugosc_kroku;
    /* Pierwsza bariera wyklucza tworzenie wątków lub procesów z pomiaru.
       Druga zatrzymuje wszystkich do uruchomienia zegara. */
    czekaj_na_barierze(dane->bariera);
    const double start = odczytaj_zegar_w_sekundach();
    czekaj_na_barierze(dane->bariera);
    do {
        wylosuj_minibatch(dane->minibatch, losowania, liczba_skladnikow, iteracje);
        for (size_t i = skladniki.poczatek; i < skladniki.koniec; i++)
            atomic_store_explicit(&dane->licznosciArr[i], 0, memory_order_relaxed);
        czekaj_na_barierze(dane->bariera);

        /* Losowania mogą się powtarzać. Bariery oddzielają zerowanie,
           zliczanie i odczyt, więc tylko inkrementacja wymaga atomowego dodawania. */
        for (size_t i = losowania.poczatek; i < losowania.koniec; i++) {
            const size_t indeks = dane->minibatch.skladnikiArr[i].numer;
            atomic_fetch_add_explicit(&dane->licznosciArr[indeks], 1, memory_order_relaxed);
        }
        czekaj_na_barierze(dane->bariera);

        if (zadanie.funkcja == FUNKCJA_ROSENBROCKA)
            policz_gradient_rosenbrocka(dane, skladniki);
        else
            policz_gradient_kwadratowej(dane, wspolrzedne);
        zaktualizuj_predkosc(dane->predkosc, tylko_do_odczytu(dane->gradient), skala, wspolrzedne);
        przesun_punkt(dane->punkt, tylko_do_odczytu(dane->predkosc), wspolrzedne);
        dane->sumyArr[numer] = suma_kwadratow(tylko_do_odczytu(dane->predkosc), wspolrzedne);
        czekaj_na_barierze(dane->bariera);

        /* Ta sama kolejność sumowania daje wszystkim tę samą decyzję o końcu.
           Pierwsza bariera kolejnej iteracji chroni sumy przed nadpisaniem. */
        double suma = 0.0;
        for (size_t i = 0; i < p; i++)
            suma += dane->sumyArr[i];
        dlugosc_kroku = sqrt(suma);
        iteracje++;
    } while (czy_liczyc_dalej(dlugosc_kroku, iteracje));

    return (PrzebiegOptymalizacji){
        .liczba_iteracji = iteracje,
        .dlugosc_ostatniego_kroku = dlugosc_kroku,
        .czas_w_sekundach = odczytaj_zegar_w_sekundach() - start,
    };
}
