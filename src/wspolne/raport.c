#include "raport.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "funkcje_testowe.h"
#include "kroki_algorytmu.h"
#include "narzedzia.h"
#include "ustawienia.h"

typedef struct {
    char znakiArr[32];
} LiczbaJson;

/* ==================== Sprawdzenie wyniku (poza pomiarem czasu) ==================== */

static double policz_wartosc_funkcji(Zadanie zadanie, WektorDoOdczytu punkt)
{
    const size_t liczba_skladnikow = policz_skladniki(zadanie);
    double suma = 0.0;
    for (size_t numer = 0; numer < liczba_skladnikow; numer++)
        suma += wartosc_skladnika(zadanie.funkcja, punkt, (Skladnik){.numer = numer});
    return suma;
}

/* Nasze residuum: w minimum gradient całej funkcji (nie minibatcha) jest zerem. */
static double policz_norme_gradientu(Zadanie zadanie, WektorDoOdczytu punkt)
{
    const size_t liczba_skladnikow = policz_skladniki(zadanie);
    Wektor gradient = utworz_wektor_zerowy(zadanie.wymiar);
    for (size_t numer = 0; numer < liczba_skladnikow; numer++)
        dodaj_gradient_skladnika(zadanie.funkcja, punkt, (Skladnik){.numer = numer}, gradient);

    const double norma = sqrt(suma_kwadratow(tylko_do_odczytu(gradient), caly_zakres(gradient.dlugosc)));
    free(gradient.wartosciArr);
    return norma;
}

static double policz_odleglosc_od_minimum(Zadanie zadanie, WektorDoOdczytu punkt)
{
    const double minimum = wspolrzedna_minimum(zadanie.funkcja);
    double suma = 0.0;
    for (size_t i = 0; i < punkt.dlugosc; i++)
        suma += kwadrat(punkt.wartosciArr[i] - minimum);
    return sqrt(suma);
}

RaportJson przygotuj_raport(Zadanie zadanie, WektorDoOdczytu punkt,
                            PrzebiegOptymalizacji przebieg)
{
    return (RaportJson){
        .funkcja = nazwa_funkcji(zadanie.funkcja),
        .wymiar = zadanie.wymiar,
        .liczba_procesorow = zadanie.liczba_procesorow,
        .rozmiar_minibatcha = policz_rozmiar_minibatcha(zadanie),
        .liczba_iteracji = przebieg.liczba_iteracji,
        .czy_zbiezny = przebieg.dlugosc_ostatniego_kroku < DOKLADNOSC,
        .dlugosc_ostatniego_kroku = przebieg.dlugosc_ostatniego_kroku,
        .wartosc_funkcji = policz_wartosc_funkcji(zadanie, punkt),
        .norma_gradientu = policz_norme_gradientu(zadanie, punkt),
        .odleglosc_od_minimum = policz_odleglosc_od_minimum(zadanie, punkt),
        .czas_w_sekundach = przebieg.czas_w_sekundach,
    };
}

/* ==================== Wypisywanie ==================== */

/* JSON nie zna NaN ani nieskończoności, więc zamiast nich jest null. */
static LiczbaJson liczba_jako_json(double liczba)
{
    LiczbaJson tekst = {.znakiArr = "null"};
    if (isfinite(liczba))
        snprintf(tekst.znakiArr, sizeof tekst.znakiArr, "%.6e", liczba);
    return tekst;
}

void wypisz_raport(RaportJson raport)
{
    printf("{\n"
           "  \"funkcja\": \"%s\",\n"
           "  \"wymiar\": %zu,\n"
           "  \"liczba_procesorow\": %zu,\n"
           "  \"rozmiar_minibatcha\": %zu,\n"
           "  \"liczba_iteracji\": %zu,\n"
           "  \"czy_zbiezny\": %s,\n"
           "  \"dlugosc_ostatniego_kroku\": %s,\n"
           "  \"wartosc_funkcji\": %s,\n"
           "  \"norma_gradientu\": %s,\n"
           "  \"odleglosc_od_minimum\": %s,\n"
           "  \"czas_w_sekundach\": %s\n"
           "}\n",
           raport.funkcja,
           raport.wymiar,
           raport.liczba_procesorow,
           raport.rozmiar_minibatcha,
           raport.liczba_iteracji,
           raport.czy_zbiezny ? "true" : "false",
           liczba_jako_json(raport.dlugosc_ostatniego_kroku).znakiArr,
           liczba_jako_json(raport.wartosc_funkcji).znakiArr,
           liczba_jako_json(raport.norma_gradientu).znakiArr,
           liczba_jako_json(raport.odleglosc_od_minimum).znakiArr,
           liczba_jako_json(raport.czas_w_sekundach).znakiArr);
}
