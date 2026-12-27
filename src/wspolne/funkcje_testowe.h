/*
 * Funkcje z Dodatku, które minimalizujemy. Każda jest sumą składników.
 * Nową funkcję dodaje się tylko w typy.h, funkcje_testowe.c i wczytywanie.c.
 */
#ifndef FUNKCJE_TESTOWE_H
#define FUNKCJE_TESTOWE_H

#include "typy.h"

const char *nazwa_funkcji(FunkcjaTestowa funkcja);
size_t policz_skladniki(Zadanie zadanie);
Wektor utworz_punkt_startowy(Zadanie zadanie);
double wspolrzedna_minimum(FunkcjaTestowa funkcja);

double wartosc_skladnika(FunkcjaTestowa funkcja, WektorDoOdczytu punkt, Skladnik skladnik);
void dodaj_gradient_skladnika(FunkcjaTestowa funkcja, WektorDoOdczytu punkt,
                              Skladnik skladnik, Wektor gradient);

#endif
