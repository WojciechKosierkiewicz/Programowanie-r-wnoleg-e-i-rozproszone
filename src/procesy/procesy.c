#include <errno.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "funkcje_testowe.h"
#include "narzedzia.h"
#include "obliczenia.h"
#include "znajdz_minimum.h"

struct Bariera {
    size_t liczba_procesow;
    pid_t rodzic;
    atomic_size_t oczekujacy;
    atomic_size_t runda;
    atomic_size_t przerwij;
};

static void *utworz_pamiec_wspolna(size_t ile, size_t rozmiar)
{
    if (ile > SIZE_MAX / rozmiar)
        zakoncz_z_bledem("za duży obszar pamięci współdzielonej");
    void *pamiec = mmap(NULL, ile * rozmiar, PROT_READ | PROT_WRITE,
                        MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (pamiec == MAP_FAILED)
        zakoncz_z_bledem("nie udało się utworzyć pamięci współdzielonej");
    return pamiec;
}

/* Gdy jeden proces zniknie, pozostali nie mogą czekać na niego w nieskończoność. */
static void sprawdz_procesy(Bariera *bariera)
{
    if (getpid() != bariera->rodzic) {
        if (getppid() != bariera->rodzic || atomic_load(&bariera->przerwij))
            _exit(EXIT_FAILURE);
        return;
    }

    siginfo_t stan = {0};
    if (waitid(P_ALL, 0, &stan, WEXITED | WNOHANG | WNOWAIT) == 0 && stan.si_pid != 0
        && (stan.si_code != CLD_EXITED || stan.si_status != EXIT_SUCCESS))
        zakoncz_z_bledem("proces potomny przerwał obliczenia");
}

void czekaj_na_barierze(Bariera *bariera)
{
    if (bariera->liczba_procesow == 1)
        return;

    const size_t moja_runda = atomic_load(&bariera->runda);
    if (atomic_fetch_add(&bariera->oczekujacy, 1) + 1 == bariera->liczba_procesow) {
        /* Ostatni proces zeruje licznik, zanim wypuści pozostałych. */
        atomic_store(&bariera->oczekujacy, 0);
        atomic_store(&bariera->runda, moja_runda + 1);
        return;
    }

    size_t proby = 0;
    while (atomic_load(&bariera->runda) == moja_runda) {
        if (++proby % 1024 == 0)
            sched_yield();
        if (proby % 65536 == 0)
            sprawdz_procesy(bariera);
    }
}

static bool poczekaj_na_dzieci(size_t ile)
{
    bool blad = false;
    for (size_t i = 0; i < ile; i++) {
        int stan;
        pid_t id;
        do {
            id = waitpid(-1, &stan, 0);
        } while (id == -1 && errno == EINTR);
        if (id == -1 || !WIFEXITED(stan) || WEXITSTATUS(stan) != EXIT_SUCCESS)
            blad = true;
    }
    return !blad;
}

PrzebiegOptymalizacji znajdz_minimum(Zadanie zadanie, Wektor punkt)
{
    const size_t p = zadanie.liczba_procesorow;
    const size_t liczba_skladnikow = policz_skladniki(zadanie);
    Bariera *bariera = utworz_pamiec_wspolna(1, sizeof(Bariera));
    bariera->liczba_procesow = p;
    bariera->rodzic = getpid();
    atomic_init(&bariera->oczekujacy, 0);
    atomic_init(&bariera->runda, 0);
    atomic_init(&bariera->przerwij, 0);
    if (!atomic_is_lock_free(&bariera->runda))
        zakoncz_z_bledem("platforma nie obsługuje wspólnych liczników bez blokad");

    /* Minibatch, gradient i prędkość mają rozłączne zakresy. Mogą zostać
       w prywatnej pamięci odziedziczonej po fork(). */
    Obliczenia dane = {
        .zadanie = zadanie,
        .punkt = {utworz_pamiec_wspolna(punkt.dlugosc, sizeof(double)), punkt.dlugosc},
        .licznosciArr = utworz_pamiec_wspolna(liczba_skladnikow, sizeof(atomic_size_t)),
        .sumyArr = utworz_pamiec_wspolna(p, sizeof(double)),
        .bariera = bariera,
    };
    const size_t bajty_punktu = punkt.dlugosc * sizeof(double);
    memcpy(dane.punkt.wartosciArr, punkt.wartosciArr, bajty_punktu);
    przygotuj_bufory(&dane);

    for (size_t i = 1; i < p; i++) {
        const pid_t id = fork();
        if (id == -1) {
            atomic_store(&bariera->przerwij, 1);
            poczekaj_na_dzieci(i - 1);
            zakoncz_z_bledem("nie udało się utworzyć procesu");
        }
        if (id == 0) {
            oblicz_kawalek(&dane, i);
            _exit(EXIT_SUCCESS);
        }
    }
    const PrzebiegOptymalizacji przebieg = oblicz_kawalek(&dane, 0);
    if (!poczekaj_na_dzieci(p - 1))
        zakoncz_z_bledem("nie wszystkie procesy zakończyły obliczenia poprawnie");
    memcpy(punkt.wartosciArr, dane.punkt.wartosciArr, bajty_punktu);

    zwolnij_bufory(&dane);
    munmap(dane.punkt.wartosciArr, bajty_punktu);
    munmap(dane.licznosciArr, liczba_skladnikow * sizeof(atomic_size_t));
    munmap(dane.sumyArr, p * sizeof(double));
    munmap(bariera, sizeof(Bariera));
    return przebieg;
}
