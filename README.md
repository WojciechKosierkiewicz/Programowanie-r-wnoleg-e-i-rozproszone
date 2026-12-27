# PRRUZ, zadanie 1: spadek gradientu z pędem

Program szuka punktu, w którym funkcja ma najmniejszą wartość. Naszym celem nie jest jednak samo minimum, tylko odpowiedź na pytanie: **o ile szybciej to policzymy na wielu rdzeniach?**

- **Badamy:** jak czas zależy od wymiaru `n` i liczby procesorów `p`, dla dwóch funkcji z Dodatku.
- **Nie badamy:** kroku uczenia, pędu i reszty stałych z `ustawienia.h`. Mają być takie same w każdej wersji, inaczej porównanie czasów nie ma sensu.

## Szybki start

Potrzebne są `gcc`, `make` i `python3`. Nic więcej nie trzeba instalować.

```bash
cd src
make
./build/sekwencyjny 4 1000
```

Argumenty to po kolei: funkcja (`1` kwadratowa, `4` Rosenbrocka), wymiar `n` i opcjonalnie liczba procesorów `p`. Wynik wychodzi jako JSON.

`make` buduje wersje dostępne na bieżącym branchu. W obu wariantach główny wątek lub proces też liczy, więc przy `p = 4` tworzymy trzech dodatkowych uczestników.

| Branch | Przykład z katalogu `src` |
|---|---|
| `zadanie-1-watki` | `./build/watki 4 1000 4` |
| `zadanie-1-procesy` | `./build/procesy 4 1000 4` |

| Polecenie | Co robi |
|---|---|
| `make` | kompiluje wszystkie wersje do `src/build/` |
| `make proba` | szybkie sprawdzenie pomiarów na malutkich rozmiarach |
| `make pomiary` | prawdziwe pomiary do sprawozdania, trwają długo |
| `make czysto` | usuwa `src/build/` |

## Co gdzie leży

```
src/
├── Makefile
├── sekwencyjny/sekwencyjny.c    wzór: pętla algorytmu na 1 procesorze
├── rownolegle/obliczenia.c      podział pracy i pętla obu wersji równoległych
├── wspolne/                     używają tego wszystkie wersje
│   ├── typy.h                   wszystkie wspólne struktury i enumy
│   ├── ustawienia.h             stałe algorytmu
│   ├── kroki_algorytmu.h/.c     klocki, z których składa się iteracja
│   ├── funkcje_testowe.h/.c     wzory dwóch funkcji i ich gradientów
│   ├── narzedzia.h/.c           pamięć, dzielenie zakresu, zegar, błędy
│   ├── wczytywanie.h/.c         argumenty programu
│   ├── raport.h/.c              sprawdzenie wyniku i JSON
│   ├── znajdz_minimum.h         jedyna funkcja, którą pisze każda wersja
│   └── main.c                   wspólny start programu
└── pomiary/pomiary.py           czasy, metryki, tabele, wykresy
proponowane/proponowane.html     przykładowe sprawozdanie na ZMYŚLONYCH danych
```

## Jak myśleć o algorytmie

Wyobraź sobie kulkę we mgle na górzystym terenie. Nie widzi doliny, czuje tylko nachylenie pod sobą, więc toczy się w dół i nabiera rozpędu.

Jedna iteracja to:

1. `wylosuj_minibatch`: wylosuj 25% składników funkcji, bo liczenie wszystkich jest drogie.
2. `wyzeruj_wektor`: wyczyść stary gradient.
3. `dodaj_gradient_minibatcha`: zsumuj nachylenia wylosowanych składników.
4. `zaktualizuj_predkosc`: 90% starej prędkości plus pchnięcie w dół.
5. `przesun_punkt`: przesuń kulkę o tę prędkość.
6. `suma_kwadratow` i `czy_liczyc_dalej`: jeśli kulka prawie stoi, kończymy (kryterium Cauchy'ego).

Iteracji **nie da się** robić równolegle, bo każda zaczyna tam, gdzie skończyła poprzednia. Dzielimy więc pracę **wewnątrz** jednej iteracji.

## Jak myśleć o zrównolegleniu

Każdy klocek dostaje `Zakres`, czyli kawałek „od–do”. Wersja sekwencyjna podaje całość. Wątek bierze swój kawałek tak (numery wątków od 0):

```c
Zakres moj_kawalek = wydziel_kawalek(caly_zakres(zadanie.wymiar), numer_watku, zadanie.liczba_procesorow);
```

| Klocek | Co dzielimy | Na co uważać |
|---|---|---|
| `wylosuj_minibatch` | minibatch | nic, każdy losuje swój kawałek |
| `wyzeruj_wektor` | współrzędne | nic |
| `dodaj_gradient_minibatcha` | minibatch | **dwa wątki mogą trafić w tę samą współrzędną** |
| `zaktualizuj_predkosc`, `przesun_punkt` | współrzędne | najpierw gradient musi być gotowy w całości |
| `suma_kwadratow` | współrzędne | dodać sumy od wszystkich, dopiero potem jeden pierwiastek |
| `czy_liczyc_dalej` | nic | jedna decyzja, wspólna dla wszystkich |

**Najtrudniejszy jest gradient.** Są trzy sensowne pomysły:

- **Własny gradient dla każdego wątku, potem sumowanie.** Najprostsze i poprawne. Dobre na pierwszą wersję, ale nie na ostatnią: sumowanie zjada większość zysku. W szybkiej próbie dało najwyżej ok. 1,7 raza na 4 wątkach, a na 8 było wolniejsze od wersji sekwencyjnej.
- **Operacje atomowe na wspólnym gradiencie.** Mało kodu, ale każde dodawanie robi się wolniejsze.
- **Każdy wątek liczy tylko składniki ze swojego kawałka współrzędnych.** Nie trzeba sumować, ale najpierw trzeba podzielić wylosowane składniki między wątki. W funkcji kwadratowej składnik dotyka trzech sąsiednich współrzędnych, więc zostaje kłopot na granicach kawałków. Tego jeszcze nie sprawdzaliśmy, ale wygląda najbardziej obiecująco.

### Jak działa podział w etapie I

1. Każdy losuje swój fragment minibatcha i zeruje własny zakres liczników. Pierwsza bariera chroni liczniki przed zbyt wczesnym dodawaniem.
2. Atomowo zliczamy wystąpienia każdego składnika, również powtórzenia. Druga bariera kończy zliczanie.
3. Każdy aktualizuje tylko swoje współrzędne. Dla Rosenbrocka dzielimy całe pary. Dla funkcji kwadratowej współrzędna `i` zależy od liczności składników `i`, `i-1` i `i-2` (indeksy od zera). Na granicy wystarczy odczytać dwa sąsiednie liczniki.
4. Po trzeciej barierze wszyscy sumują częściowe kwadraty normy w tej samej kolejności i sprawdzają to samo kryterium Cauchy'ego.

## Jak dodać swoją wersję

Przykład dla wątków:

1. Skopiuj `src/sekwencyjny/sekwencyjny.c` jako `src/watki/watki.c`.
2. Usuń sprawdzenie `liczba_procesorow != 1` i podziel pracę w środku `znajdz_minimum`. Reszty plików nie ruszaj.
3. W `src/Makefile` dopisz wersję do listy i dodaj jej regułę (wcięcia muszą być tabulatorem):

   ```make
   wszystko: build/sekwencyjny build/watki

   build/watki: watki/watki.c $(WSPOLNE_KODY) $(WSPOLNE_NAGLOWKI)
   	mkdir -p build
   	$(KOMPILATOR) $(FLAGI) -pthread -o $@ $< $(WSPOLNE_KODY) -lm
   ```

4. Porównaj wynik z wersją sekwencyjną. Minibatche są takie same dla każdego `p`, więc **liczba iteracji powinna wyjść prawie identyczna**. Jeśli jest wyraźnie inna, to błąd, a nie pech.

   ```bash
   make && ./build/sekwencyjny 4 1000 && ./build/watki 4 1000 4
   ```

Skrypt pomiarowy wybiera z `build/` programy, które mają w `src/` katalog o tej samej nazwie. Dzięki temu po zmianie brancha pomija binarki z drugiego wariantu.

### Pułapki

- **Mac i wątki:** macOS nie ma `pthread_barrier_t`. Barierę trzeba zrobić samemu z `pthread_mutex_t` i `pthread_cond_t` albo pracować na Linuksie.
- **Procesy (`fork`):** zwykła pamięć po `fork` nie jest wspólna. `utworz_wektor_zerowy` tu nie wystarczy, wspólne wektory trzeba zrobić przez `mmap` z `MAP_SHARED | MAP_ANONYMOUS`.
- **MPI (etap II):** `main.c` wykona się w każdym procesie, a JSON ma wypisać tylko jeden. Ta wersja będzie potrzebowała własnego `main` i `mpirun` w funkcji `polecenie` w `pomiary.py`.
- **Tworzenie wątków w każdej iteracji** zabije przyspieszenie, bo iteracji jest nawet ponad 150 tysięcy. Utwórz je raz, przed pętlą.
- **Małe `n`:** wątki będą **wolniejsze** od wersji sekwencyjnej, bo więcej czekają na siebie, niż liczą. To nie błąd. Przyspieszenia szukajcie przy dużych `n`, małe służą tylko do sprawdzania poprawności.

## Pomiary

```bash
cd src
make pomiary
```

Sama wersja sekwencyjna zajmie około 15-20 minut, a każda równoległa pewnie kolejne kilkadziesiąt. Każdy pomiar jest powtarzany 3 razy i liczy się mediana. Wyniki trafiają do nowego folderu `src/pomiary/wyniki/<data>/`, więc stare nigdy nie znikają:

- `wyniki.md`: wszystko w jednym miejscu, tabele razem z wykresami,
- `przyspieszenie_*.svg`, `wydajnosc_*.svg`: te same wykresy jako osobne pliki, każde `n` ma swoją krzywą,
- `czas_sekwencyjny_*.svg`: jak czas jednego procesora rośnie z `n`,
- `metryki.csv`: to samo w liczbach,
- `pomiary.csv`: surowe czasy z każdego uruchomienia.

Wymiary, liczby procesorów i liczbę powtórzeń zmienia się na górze `pomiary.py`. Same tabele i wykresy można zrobić jeszcze raz bez mierzenia: `python3 pomiary/pomiary.py --przelicz pomiary/wyniki/<data>`.

### Co znaczą metryki (wykład 1)

| Metryka | Wzór | Po ludzku |
|---|---|---|
| Przyspieszenie | `S(n,p) = T(n,1) / T(n,p)` | ile razy szybciej |
| Wydajność | `S%(n,p) = S(n,p) / p · 100%` | jaka część mocy procesorów się nie marnuje |
| Udział części sekwencyjnej | `β(n,1)` z prawa Amdahla | ile pracy zachowuje się tak, jakby nie dało się jej podzielić („brak”, gdy nie ma przyspieszenia) |

`T(n,1)` to zawsze czas wersji sekwencyjnej. Wersja równoległa z `p = 1` bywa trochę wolniejsza i to normalne, bo ma narzut na wątki.

Poprawność wyniku pokazują **norma gradientu** (nasze residuum, w minimum równe zero) i **odległość od znanego minimum**. Ich liczenie nie wchodzi do czasu.

### Żeby czasy były coś warte

- Wszystkie wersje mierzcie na **tym samym komputerze**, najlepiej w jednym `make pomiary`.
- Laptop pod ładowarkę, inne programy zamknięte.
- Nie wszystkie rdzenie są równe. Mac z 4 szybkimi i 4 oszczędnymi rdzeniami nie da ośmiokrotnego przyspieszenia przy `p = 8`. Warto o tym napisać w sprawozdaniu.

## Co jest, a czego brakuje do etapu I (6 stycznia 2027)

- [x] wersja sekwencyjna z kryterium Cauchy'ego
- [x] sprawdzanie poprawności wyniku
- [x] skrypt do pomiarów, tabel i wykresów
- [ ] połączenie wersji wątkowej i procesowej do wspólnych pomiarów
- [ ] pełne pomiary na jednym komputerze
- [ ] sprawozdanie (dla inspiracji: `proponowane/proponowane.html`, liczby są tam zmyślone) i ZIP z kodem na LeONie

## Zasady w kodzie

- Nazwy po polsku, bez polskich znaków. Tablice mają końcówkę `Arr`.
- Struktury trzymają same dane. Żadnych obiektów, to wymóg projektu.
- Stałe zmieniamy tylko w `ustawienia.h`, dla wszystkich naraz.
- Każdy pracuje na swoim branchu i w swoim folderze. Zmiany w `wspolne/` wpływają na wszystkich, więc najpierw daj znać reszcie.
