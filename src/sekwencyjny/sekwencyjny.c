/*
 * Zadanie 1: stochastyczny spadek gradientu z pędem
 * (algorytm 8.2, deeplearningbook.org), wersja sekwencyjna.
 *
 * To jest wzór dla wersji równoległych: te same klocki w tej samej kolejności,
 * tylko tutaj jeden procesor robi zawsze cały zakres.
 */
#include <math.h>
#include <stdlib.h>

#include "funkcje_testowe.h"
#include "kroki_algorytmu.h"
#include "narzedzia.h"
#include "znajdz_minimum.h"

PrzebiegOptymalizacji znajdz_minimum(Zadanie zadanie, Wektor punkt)
{
    if (zadanie.liczba_procesorow != 1)
        zakoncz_z_bledem("wersja sekwencyjna działa tylko na 1 procesorze");

    const size_t liczba_skladnikow = policz_skladniki(zadanie);
    const double skala_gradientu = policz_skale_gradientu(zadanie);

    Minibatch minibatch = utworz_minibatch(policz_rozmiar_minibatcha(zadanie));
    Wektor gradient = utworz_wektor_zerowy(zadanie.wymiar);
    Wektor predkosc = utworz_wektor_zerowy(zadanie.wymiar);

    const Zakres caly_minibatch = caly_zakres(minibatch.rozmiar);
    const Zakres wszystkie_wspolrzedne = caly_zakres(zadanie.wymiar);

    size_t liczba_iteracji = 0;
    double dlugosc_kroku;
    const double chwila_startu = odczytaj_zegar_w_sekundach();
    do {
        wylosuj_minibatch(minibatch, caly_minibatch, liczba_skladnikow, liczba_iteracji);

        wyzeruj_wektor(gradient, wszystkie_wspolrzedne);
        dodaj_gradient_minibatcha(zadanie.funkcja, tylko_do_odczytu(punkt),
                                  minibatch, caly_minibatch, gradient);

        zaktualizuj_predkosc(predkosc, tylko_do_odczytu(gradient),
                             skala_gradientu, wszystkie_wspolrzedne);
        przesun_punkt(punkt, tylko_do_odczytu(predkosc), wszystkie_wspolrzedne);

        dlugosc_kroku = sqrt(suma_kwadratow(tylko_do_odczytu(predkosc), wszystkie_wspolrzedne));
        liczba_iteracji++;
    } while (czy_liczyc_dalej(dlugosc_kroku, liczba_iteracji));
    const double chwila_konca = odczytaj_zegar_w_sekundach();

    free(minibatch.skladnikiArr);
    free(gradient.wartosciArr);
    free(predkosc.wartosciArr);

    return (PrzebiegOptymalizacji){
        .liczba_iteracji = liczba_iteracji,
        .dlugosc_ostatniego_kroku = dlugosc_kroku,
        .czas_w_sekundach = chwila_konca - chwila_startu,
    };
}
