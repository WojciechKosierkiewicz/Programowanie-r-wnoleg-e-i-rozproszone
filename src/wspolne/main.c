/* Wspólny start programu. Makefile dokleja do niego jedną z wersji znajdz_minimum. */
#include <stdlib.h>

#include "funkcje_testowe.h"
#include "narzedzia.h"
#include "raport.h"
#include "wczytywanie.h"
#include "znajdz_minimum.h"

int main(int liczba_argumentow, char **argumentyArr)
{
    const Zadanie zadanie = wczytaj_zadanie(liczba_argumentow, argumentyArr);
    Wektor punkt = utworz_punkt_startowy(zadanie);

    const PrzebiegOptymalizacji przebieg = znajdz_minimum(zadanie, punkt);
    wypisz_raport(przygotuj_raport(zadanie, tylko_do_odczytu(punkt), przebieg));

    free(punkt.wartosciArr);
    return EXIT_SUCCESS;
}
