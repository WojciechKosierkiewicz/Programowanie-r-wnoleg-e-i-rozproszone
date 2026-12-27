#include "funkcje_testowe.h"

#include "narzedzia.h"

/* ==================== Funkcja kwadratowa ==================== */

static double wartosc_skladnika_kwadratowej(WektorDoOdczytu punkt, Skladnik skladnik)
{
    const double pierwsza = punkt.wartosciArr[skladnik.numer];
    const double druga = punkt.wartosciArr[skladnik.numer + 1];
    const double trzecia = punkt.wartosciArr[skladnik.numer + 2];
    return 100 * (kwadrat(trzecia) + kwadrat(druga)) + kwadrat(pierwsza);
}

static void dodaj_gradient_skladnika_kwadratowej(WektorDoOdczytu punkt, Skladnik skladnik,
                                                 Wektor gradient)
{
    const size_t numer_pierwszej = skladnik.numer;
    const size_t numer_drugiej = skladnik.numer + 1;
    const size_t numer_trzeciej = skladnik.numer + 2;

    gradient.wartosciArr[numer_pierwszej] += 2 * punkt.wartosciArr[numer_pierwszej];
    gradient.wartosciArr[numer_drugiej] += 200 * punkt.wartosciArr[numer_drugiej];
    gradient.wartosciArr[numer_trzeciej] += 200 * punkt.wartosciArr[numer_trzeciej];
}

/* ==================== Funkcja Rosenbrocka ==================== */

static double wartosc_skladnika_rosenbrocka(WektorDoOdczytu punkt, Skladnik skladnik)
{
    const double pierwsza = punkt.wartosciArr[2 * skladnik.numer];
    const double druga = punkt.wartosciArr[2 * skladnik.numer + 1];
    return 100 * kwadrat(druga - kwadrat(pierwsza)) + kwadrat(1 - pierwsza);
}

static void dodaj_gradient_skladnika_rosenbrocka(WektorDoOdczytu punkt, Skladnik skladnik,
                                                 Wektor gradient)
{
    const size_t numer_pierwszej = 2 * skladnik.numer;
    const size_t numer_drugiej = 2 * skladnik.numer + 1;
    const double pierwsza = punkt.wartosciArr[numer_pierwszej];
    const double druga = punkt.wartosciArr[numer_drugiej];
    const double odchylenie_od_doliny = druga - kwadrat(pierwsza);

    gradient.wartosciArr[numer_pierwszej] += -400 * pierwsza * odchylenie_od_doliny - 2 * (1 - pierwsza);
    gradient.wartosciArr[numer_drugiej] += 200 * odchylenie_od_doliny;
}

/* ==================== Wybór funkcji testowej ==================== */

const char *nazwa_funkcji(FunkcjaTestowa funkcja)
{
    switch (funkcja) {
    case FUNKCJA_KWADRATOWA:  return "kwadratowa";
    case FUNKCJA_ROSENBROCKA: return "rosenbrocka";
    }
    zakoncz_z_bledem("nieznana funkcja testowa");
}

size_t policz_skladniki(Zadanie zadanie)
{
    switch (zadanie.funkcja) {
    case FUNKCJA_KWADRATOWA:  return zadanie.wymiar - 2;
    case FUNKCJA_ROSENBROCKA: return zadanie.wymiar / 2;
    }
    zakoncz_z_bledem("nieznana funkcja testowa");
}

static double wspolrzedna_startowa(FunkcjaTestowa funkcja, size_t numer_wspolrzednej)
{
    switch (funkcja) {
    case FUNKCJA_KWADRATOWA:  return 3.0;
    case FUNKCJA_ROSENBROCKA: return numer_wspolrzednej % 2 == 0 ? -1.2 : 1.0;
    }
    zakoncz_z_bledem("nieznana funkcja testowa");
}

Wektor utworz_punkt_startowy(Zadanie zadanie)
{
    Wektor punkt = utworz_wektor_zerowy(zadanie.wymiar);
    for (size_t i = 0; i < punkt.dlugosc; i++)
        punkt.wartosciArr[i] = wspolrzedna_startowa(zadanie.funkcja, i);
    return punkt;
}

/* W minimum wszystkie współrzędne są takie same. */
double wspolrzedna_minimum(FunkcjaTestowa funkcja)
{
    switch (funkcja) {
    case FUNKCJA_KWADRATOWA:  return 0.0;
    case FUNKCJA_ROSENBROCKA: return 1.0;
    }
    zakoncz_z_bledem("nieznana funkcja testowa");
}

double wartosc_skladnika(FunkcjaTestowa funkcja, WektorDoOdczytu punkt, Skladnik skladnik)
{
    switch (funkcja) {
    case FUNKCJA_KWADRATOWA:  return wartosc_skladnika_kwadratowej(punkt, skladnik);
    case FUNKCJA_ROSENBROCKA: return wartosc_skladnika_rosenbrocka(punkt, skladnik);
    }
    zakoncz_z_bledem("nieznana funkcja testowa");
}

void dodaj_gradient_skladnika(FunkcjaTestowa funkcja, WektorDoOdczytu punkt,
                              Skladnik skladnik, Wektor gradient)
{
    switch (funkcja) {
    case FUNKCJA_KWADRATOWA:
        dodaj_gradient_skladnika_kwadratowej(punkt, skladnik, gradient);
        return;
    case FUNKCJA_ROSENBROCKA:
        dodaj_gradient_skladnika_rosenbrocka(punkt, skladnik, gradient);
        return;
    }
    zakoncz_z_bledem("nieznana funkcja testowa");
}
