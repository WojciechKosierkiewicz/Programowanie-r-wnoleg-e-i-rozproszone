/*
 * Wszystkie wspólne struktury i enumy. Same dane, żadnej logiki.
 *
 * Jak czytać nazwy:
 *   ...Arr - tablica, czyli wiele wartości ułożonych jedna za drugą
 */
#ifndef TYPY_H
#define TYPY_H

#include <stdbool.h>
#include <stddef.h>

/* Wartości to numery funkcji w Dodatku do treści projektu. */
typedef enum {
    FUNKCJA_KWADRATOWA = 1,
    FUNKCJA_ROSENBROCKA = 4
} FunkcjaTestowa;

/* Co mamy policzyć. We wzorach z wykładu: wymiar to n, liczba_procesorow to p. */
typedef struct {
    FunkcjaTestowa funkcja;
    size_t wymiar;
    size_t liczba_procesorow;
} Zadanie;

typedef struct {
    double *wartosciArr;
    size_t dlugosc;
} Wektor;

typedef struct {
    const double *wartosciArr;
    size_t dlugosc;
} WektorDoOdczytu;

/* Osobny typ, żeby kompilator nie pozwolił pomylić numeru składnika sumy
   z numerem współrzędnej wektora. */
typedef struct {
    size_t numer;
} Skladnik;

typedef struct {
    Skladnik *skladnikiArr;
    size_t rozmiar;
} Minibatch;

/* Kawałek pracy: od początku włącznie do końca wyłącznie. */
typedef struct {
    size_t poczatek;
    size_t koniec;
} Zakres;

/* To zwraca każda wersja algorytmu, sekwencyjna i równoległa. */
typedef struct {
    size_t liczba_iteracji;
    double dlugosc_ostatniego_kroku;
    double czas_w_sekundach;
} PrzebiegOptymalizacji;

/* Pola odpowiadają jeden do jednego polom wypisywanego JSON-a. */
typedef struct {
    const char *funkcja;
    size_t wymiar;
    size_t liczba_procesorow;
    size_t rozmiar_minibatcha;
    size_t liczba_iteracji;
    bool czy_zbiezny;
    double dlugosc_ostatniego_kroku;
    double wartosc_funkcji;
    double norma_gradientu;
    double odleglosc_od_minimum;
    double czas_w_sekundach;
} RaportJson;

#endif
