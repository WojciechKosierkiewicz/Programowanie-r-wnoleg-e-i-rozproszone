"""
Pomiary do sprawozdania: uruchamia wszystkie wersje z folderu build/,
liczy metryki z wykładu 1 i zapisuje tabele oraz wykresy.

    make pomiary                               pełne pomiary (długo!)
    make proba                                 malutkie rozmiary, tylko sprawdzenie
    python3 pomiary/pomiary.py --przelicz FOLDER   same tabele i wykresy z gotowych pomiarów

Nie wymaga instalowania żadnych bibliotek.
"""
import csv
import datetime
import json
import os
import platform
import statistics
import subprocess
import sys
from pathlib import Path
from typing import Dict, List, Optional, Tuple, TypedDict

# ==================== Co mierzymy ====================

# Największe rozmiary dobrane tak, żeby wersja sekwencyjna liczyła poniżej 2 minut.
WYMIARY_ARR: Dict[int, List[int]] = {
    1: [225_000, 450_000, 900_000],  # kwadratowa
    4: [60_000, 120_000, 240_000],  # Rosenbrocka
}
LICZBY_PROCESOROW_ARR: List[int] = [1, 2, 4, 8]
LICZBA_POWTORZEN = 3

WYMIARY_PROBNE_ARR: Dict[int, List[int]] = {1: [2_000, 4_000], 4: [2_000, 4_000]}
LICZBY_PROCESOROW_PROBNE_ARR: List[int] = [1, 2]

# Większa różnica liczby iteracji znaczy, że wersje nie liczą tego samego.
DOPUSZCZALNA_ROZNICA_ITERACJI = 0.05

WERSJA_SEKWENCYJNA = "sekwencyjny"
FOLDER_SRC = Path(__file__).resolve().parent.parent
FOLDER_PROGRAMOW = FOLDER_SRC / "build"
FOLDER_WYNIKOW = FOLDER_SRC / "pomiary" / "wyniki"

# ==================== Typy ====================

Pomiar = TypedDict("Pomiar", {
    "wersja": str,
    "funkcja": str,
    "wymiar": int,
    "liczba_procesorow": int,
    "powtorzenie": int,
    "liczba_iteracji": int,
    "czy_zbiezny": bool,
    "norma_gradientu": Optional[float],
    "odleglosc_od_minimum": Optional[float],
    "czas_w_sekundach": float,
})

Metryki = TypedDict("Metryki", {
    "wersja": str,
    "funkcja": str,
    "wymiar": int,
    "liczba_procesorow": int,
    "czas_sekwencyjny": float,
    "czas": float,
    "przyspieszenie": float,
    "wydajnosc_procent": float,
    "udzial_czesci_sekwencyjnej": Optional[float],
    "liczba_iteracji": int,
    "liczba_iteracji_sekwencyjnie": int,
    "czy_zbiezny": bool,
    "norma_gradientu": Optional[float],
    "odleglosc_od_minimum": Optional[float],
})

Punkt = Tuple[int, float]
Krzywa = TypedDict("Krzywa", {"nazwa": str, "punktyArr": List[Punkt]})

# ==================== Uruchamianie programów ====================


def znajdz_wersje_rownolegle() -> List[str]:
    # Po zmianie brancha w build/ może zostać program, którego źródeł już nie ma.
    return sorted(
        plik.name for plik in FOLDER_PROGRAMOW.iterdir()
        if plik.is_file() and os.access(plik, os.X_OK) and plik.name != WERSJA_SEKWENCYJNA
        and (FOLDER_SRC / plik.name).is_dir()
    )


def polecenie(wersja: str, funkcja: int, wymiar: int, liczba_procesorow: int) -> List[str]:
    """Wersja na MPI będzie tu potrzebowała na początku: mpirun -np <liczba_procesorow>."""
    return [str(FOLDER_PROGRAMOW / wersja), str(funkcja), str(wymiar), str(liczba_procesorow)]


def zmierz_raz(wersja: str, funkcja: int, wymiar: int, liczba_procesorow: int, powtorzenie: int) -> Pomiar:
    wynik = subprocess.run(polecenie(wersja, funkcja, wymiar, liczba_procesorow),
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True)
    if wynik.returncode != 0:
        sys.exit(f"Program {wersja} zakończył się błędem: {wynik.stderr.strip()}")
    raport = json.loads(wynik.stdout)
    return {
        "wersja": wersja,
        "funkcja": raport["funkcja"],
        "wymiar": raport["wymiar"],
        "liczba_procesorow": raport["liczba_procesorow"],
        "powtorzenie": powtorzenie,
        "liczba_iteracji": raport["liczba_iteracji"],
        "czy_zbiezny": raport["czy_zbiezny"],
        "norma_gradientu": raport["norma_gradientu"],
        "odleglosc_od_minimum": raport["odleglosc_od_minimum"],
        "czas_w_sekundach": raport["czas_w_sekundach"],
    }


def zmierz_wszystko(plik_pomiarow: Path, wymiaryArr: Dict[int, List[int]],
                    liczby_procesorowArr: List[int], liczba_powtorzen: int) -> None:
    zadaniaArr = [
        (wersja, funkcja, wymiar, liczba_procesorow, powtorzenie)
        for funkcja, wymiary_funkcjiArr in wymiaryArr.items()
        for wymiar in wymiary_funkcjiArr
        for wersja in [WERSJA_SEKWENCYJNA] + znajdz_wersje_rownolegle()
        for liczba_procesorow in ([1] if wersja == WERSJA_SEKWENCYJNA else liczby_procesorowArr)
        for powtorzenie in range(1, liczba_powtorzen + 1)
    ]
    with plik_pomiarow.open("w", newline="", encoding="utf-8") as plik:
        zapis = csv.DictWriter(plik, fieldnames=list(Pomiar.__annotations__))
        zapis.writeheader()
        for numer, zadanie in enumerate(zadaniaArr, start=1):
            pomiar = zmierz_raz(*zadanie)
            zapis.writerow(pomiar)
            plik.flush()  # po przerwaniu Ctrl+C zostaje wszystko, co już zmierzone
            print(f"[{numer}/{len(zadaniaArr)}] {pomiar['wersja']}, {pomiar['funkcja']}, "
                  f"n = {pomiar['wymiar']}, p = {pomiar['liczba_procesorow']}: "
                  f"{pomiar['czas_w_sekundach']:.2f} s", flush=True)


def liczba_lub_brak(tekst: str) -> Optional[float]:
    return float(tekst) if tekst else None


def wczytaj_pomiary(plik_pomiarow: Path) -> List[Pomiar]:
    with plik_pomiarow.open(newline="", encoding="utf-8") as plik:
        return [{
            "wersja": wiersz["wersja"],
            "funkcja": wiersz["funkcja"],
            "wymiar": int(wiersz["wymiar"]),
            "liczba_procesorow": int(wiersz["liczba_procesorow"]),
            "powtorzenie": int(wiersz["powtorzenie"]),
            "liczba_iteracji": int(wiersz["liczba_iteracji"]),
            "czy_zbiezny": wiersz["czy_zbiezny"] == "True",
            "norma_gradientu": liczba_lub_brak(wiersz["norma_gradientu"]),
            "odleglosc_od_minimum": liczba_lub_brak(wiersz["odleglosc_od_minimum"]),
            "czas_w_sekundach": float(wiersz["czas_w_sekundach"]),
        } for wiersz in csv.DictReader(plik)]


# ==================== Metryki z wykładu 1 ====================


def policz_przyspieszenie(czas_sekwencyjny: float, czas: float) -> float:
    """Wzór (1): S(n,p) = T(n,1) / T(n,p)"""
    return czas_sekwencyjny / czas


def policz_wydajnosc_procent(przyspieszenie: float, liczba_procesorow: int) -> float:
    """Wzór (15): S%(n,p) = S(n,p) / p * 100%"""
    return przyspieszenie / liczba_procesorow * 100


def policz_udzial_czesci_sekwencyjnej(przyspieszenie: float, liczba_procesorow: int) -> Optional[float]:
    """Beta(n,1) wyliczone z prawa Amdahla, wzór (5). Prawo pomija narzuty, więc nie da się go
    użyć, gdy wersja równoległa jest wolniejsza od sekwencyjnej, ani dla p = 1."""
    if liczba_procesorow == 1 or przyspieszenie < 1:
        return None
    return (1 / przyspieszenie - 1 / liczba_procesorow) / (1 - 1 / liczba_procesorow)


def policz_metryki(pomiaryArr: List[Pomiar]) -> List[Metryki]:
    grupy: Dict[Tuple[str, str, int, int], List[Pomiar]] = {}
    for pomiar in pomiaryArr:
        klucz = (pomiar["wersja"], pomiar["funkcja"], pomiar["wymiar"], pomiar["liczba_procesorow"])
        grupy.setdefault(klucz, []).append(pomiar)

    metrykiArr: List[Metryki] = []
    for (wersja, funkcja, wymiar, liczba_procesorow), grupaArr in grupy.items():
        sekwencyjneArr = grupy.get((WERSJA_SEKWENCYJNA, funkcja, wymiar, 1))
        if sekwencyjneArr is None:
            sys.exit(f"Brak pomiaru sekwencyjnego: {funkcja}, n = {wymiar}")
        czas_sekwencyjny = statistics.median(p["czas_w_sekundach"] for p in sekwencyjneArr)
        czas = statistics.median(p["czas_w_sekundach"] for p in grupaArr)
        przyspieszenie = policz_przyspieszenie(czas_sekwencyjny, czas)
        metrykiArr.append({
            "wersja": wersja,
            "funkcja": funkcja,
            "wymiar": wymiar,
            "liczba_procesorow": liczba_procesorow,
            "czas_sekwencyjny": czas_sekwencyjny,
            "czas": czas,
            "przyspieszenie": przyspieszenie,
            "wydajnosc_procent": policz_wydajnosc_procent(przyspieszenie, liczba_procesorow),
            "udzial_czesci_sekwencyjnej": policz_udzial_czesci_sekwencyjnej(przyspieszenie, liczba_procesorow),
            "liczba_iteracji": grupaArr[0]["liczba_iteracji"],
            "liczba_iteracji_sekwencyjnie": sekwencyjneArr[0]["liczba_iteracji"],
            "czy_zbiezny": all(p["czy_zbiezny"] for p in grupaArr),
            "norma_gradientu": grupaArr[0]["norma_gradientu"],
            "odleglosc_od_minimum": grupaArr[0]["odleglosc_od_minimum"],
        })
    return metrykiArr


def znajdz_ostrzezenia(metrykiArr: List[Metryki]) -> List[str]:
    ostrzezeniaArr: List[str] = []
    for m in metrykiArr:
        opis = f"{m['wersja']}, {m['funkcja']}, n = {m['wymiar']}, p = {m['liczba_procesorow']}"
        if not m["czy_zbiezny"]:
            ostrzezeniaArr.append(f"{opis}: algorytm nie zbiegł, wynik jest do wyrzucenia")
        roznica = abs(m["liczba_iteracji"] / m["liczba_iteracji_sekwencyjnie"] - 1)
        if roznica > DOPUSZCZALNA_ROZNICA_ITERACJI:
            ostrzezeniaArr.append(f"{opis}: liczba iteracji inna niż sekwencyjnie o {roznica:.0%}, "
                                  "więc przyspieszenie nie mówi tylko o zrównolegleniu")
    return ostrzezeniaArr


# ==================== Tabele ====================


def po_polsku(liczba: Optional[float], format_liczby: str) -> str:
    return "brak" if liczba is None else format(liczba, format_liczby).replace(".", ",")


def tysiacami(liczba: int) -> str:
    return f"{liczba:,}".replace(",", " ")


def napisz_wyniki(metrykiArr: List[Metryki], ostrzezeniaArr: List[str]) -> str:
    linieArr = ["# Wyniki pomiarów", "",
                f"Komputer: {platform.platform()}, liczba rdzeni: {os.cpu_count()}", ""]
    if ostrzezeniaArr:
        linieArr += ["## Uwaga", ""] + [f"- {ostrzezenie}" for ostrzezenie in ostrzezeniaArr] + [""]

    linieArr += ["## Wersja sekwencyjna", "",
                 "| Funkcja | n | T(n,1) [s] | Iteracje | Norma gradientu | Odległość od minimum |",
                 "|---|---:|---:|---:|---:|---:|"]
    linieArr += [
        f"| {m['funkcja']} | {tysiacami(m['wymiar'])} | {po_polsku(m['czas'], '.2f')} "
        f"| {tysiacami(m['liczba_iteracji'])} | {po_polsku(m['norma_gradientu'], '.2e')} "
        f"| {po_polsku(m['odleglosc_od_minimum'], '.2e')} |"
        for m in metrykiArr if m["wersja"] == WERSJA_SEKWENCYJNA
    ]
    for funkcja in funkcje_testowe(metrykiArr):
        linieArr += wstaw_wykres(f"Czas sekwencyjny, funkcja {funkcja}", "czas", WERSJA_SEKWENCYJNA, funkcja)
    for wersja, funkcja in pary_wersja_funkcja(metrykiArr):
        linieArr += ["", f"## Wersja {wersja}, funkcja {funkcja}", "",
                     "| n | p | T(n,p) [s] | S(n,p) | S%(n,p) | β(n,1) | Iteracje | Norma gradientu |",
                     "|---:|---:|---:|---:|---:|---:|---:|---:|"]
        linieArr += [
            f"| {tysiacami(m['wymiar'])} | {m['liczba_procesorow']} | {po_polsku(m['czas'], '.2f')} "
            f"| {po_polsku(m['przyspieszenie'], '.2f')} | {po_polsku(m['wydajnosc_procent'], '.0f')}% "
            f"| {po_polsku(m['udzial_czesci_sekwencyjnej'], '.3f')} | {tysiacami(m['liczba_iteracji'])} "
            f"| {po_polsku(m['norma_gradientu'], '.2e')} |"
            for m in metrykiArr if (m["wersja"], m["funkcja"]) == (wersja, funkcja)
        ]
        linieArr += wstaw_wykres("Przyspieszenie", "przyspieszenie", wersja, funkcja)
        linieArr += wstaw_wykres("Wydajność", "wydajnosc", wersja, funkcja)
    return "\n".join(linieArr) + "\n"


def nazwa_wykresu(metryka: str, wersja: str, funkcja: str) -> str:
    return f"{metryka}_{wersja}_{funkcja}.svg"


def wstaw_wykres(opis: str, metryka: str, wersja: str, funkcja: str) -> List[str]:
    return ["", f"![{opis}]({nazwa_wykresu(metryka, wersja, funkcja)})"]


def funkcje_testowe(metrykiArr: List[Metryki]) -> List[str]:
    return sorted({m["funkcja"] for m in metrykiArr})


def pary_wersja_funkcja(metrykiArr: List[Metryki]) -> List[Tuple[str, str]]:
    return sorted({(m["wersja"], m["funkcja"]) for m in metrykiArr if m["wersja"] != WERSJA_SEKWENCYJNA})


def zapisz_metryki(plik_metryk: Path, metrykiArr: List[Metryki]) -> None:
    with plik_metryk.open("w", newline="", encoding="utf-8") as plik:
        zapis = csv.DictWriter(plik, fieldnames=list(Metryki.__annotations__))
        zapis.writeheader()
        zapis.writerows(metrykiArr)


# ==================== Wykresy (SVG) ====================

SZEROKOSC, WYSOKOSC = 720, 460
LEWY, PRAWY, GORNY, DOLNY = 70, 40, 96, 56  # marginesy
KOLOR_TEKSTU, KOLOR_OPISU, KOLOR_SIATKI, KOLOR_OSI = "#191919", "#666666", "#e7e7e7", "#c2c2c2"
KOLORY_ARR = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17"]


def napis(x: float, y: float, tekst: str, wyrownanie: str = "start",
          kolor: str = KOLOR_OPISU, rozmiar: int = 13, dodatki: str = "") -> str:
    return (f'<text x="{x:.1f}" y="{y:.1f}" text-anchor="{wyrownanie}" fill="{kolor}" '
            f'font-size="{rozmiar}" {dodatki}>{tekst}</text>')


def znacznik(x: float, y: float, numer_krzywej: int) -> str:
    """Oprócz koloru każda krzywa ma swój kształt, żeby dało się ją poznać na czarno-białym wydruku."""
    wyglad = f'fill="{KOLORY_ARR[numer_krzywej]}" stroke="#ffffff" stroke-width="2"'
    ksztalt = numer_krzywej % 3
    if ksztalt == 0:
        return f'<circle cx="{x:.1f}" cy="{y:.1f}" r="6" {wyglad}/>'
    if ksztalt == 1:
        return f'<rect x="{x - 5.5:.1f}" y="{y - 5.5:.1f}" width="11" height="11" {wyglad}/>'
    return f'<path d="M{x:.1f} {y - 7:.1f} l7 12 h-14 z" {wyglad}/>'


def ladny_odstep(maksimum: float) -> float:
    for odstep in (0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1, 2, 5, 10, 20, 50, 100):
        if maksimum / odstep <= 6:
            return odstep
    return maksimum / 5


def narysuj_wykres(plik_wykresu: Path, tytul: str, opis_osi_x: str, opis_osi_y: str,
                   krzyweArr: List[Krzywa], idealna: Optional[Krzywa] = None) -> None:
    if len(krzyweArr) > len(KOLORY_ARR):
        sys.exit(f"Na jednym wykresie zmieści się najwyżej {len(KOLORY_ARR)} krzywych")

    wszystkie_krzyweArr = krzyweArr + ([idealna] if idealna else [])
    podpisy_osi_xArr = sorted({x for krzywa in krzyweArr for x, _ in krzywa["punktyArr"]})
    najwieksza_wartosc = max(y for krzywa in wszystkie_krzyweArr for _, y in krzywa["punktyArr"])
    odstep = ladny_odstep(najwieksza_wartosc)
    szczyt_osi = odstep * -(-najwieksza_wartosc // odstep)
    zakres_osi_x = max(podpisy_osi_xArr[-1] - podpisy_osi_xArr[0], 1)

    def na_x(x: float) -> float:
        return LEWY + (x - podpisy_osi_xArr[0]) / zakres_osi_x * (SZEROKOSC - LEWY - PRAWY)

    def na_y(wartosc: float) -> float:
        return WYSOKOSC - DOLNY - wartosc / szczyt_osi * (WYSOKOSC - GORNY - DOLNY)

    def lamana(punktyArr: List[Punkt]) -> str:
        return " ".join(f"{na_x(x):.1f},{na_y(y):.1f}" for x, y in punktyArr)

    elementyArr = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {SZEROKOSC} {WYSOKOSC}" '
        f'width="{SZEROKOSC}" height="{WYSOKOSC}" font-family="Helvetica, Arial, sans-serif">',
        f'<rect width="{SZEROKOSC}" height="{WYSOKOSC}" fill="#ffffff"/>',
        napis(16, 28, tytul, kolor=KOLOR_TEKSTU, rozmiar=17, dodatki='font-weight="bold"'),
        napis(16, 82, opis_osi_y),
        napis((LEWY + SZEROKOSC - PRAWY) / 2, WYSOKOSC - 12, opis_osi_x, "middle"),
    ]
    for numer in range(int(round(szczyt_osi / odstep)) + 1):
        wartosc = numer * odstep
        kolor = KOLOR_OSI if numer == 0 else KOLOR_SIATKI
        elementyArr.append(f'<line x1="{LEWY}" x2="{SZEROKOSC - PRAWY}" y1="{na_y(wartosc):.1f}" '
                           f'y2="{na_y(wartosc):.1f}" stroke="{kolor}"/>')
        elementyArr.append(napis(LEWY - 10, na_y(wartosc) + 4, f"{wartosc:g}".replace(".", ","), "end"))
    for x in podpisy_osi_xArr:
        elementyArr.append(napis(na_x(x), WYSOKOSC - DOLNY + 20, tysiacami(x), "middle"))

    if idealna:
        elementyArr.append(f'<polyline points="{lamana(idealna["punktyArr"])}" fill="none" '
                           f'stroke="{KOLOR_OPISU}" stroke-width="1.5" stroke-dasharray="6 4"/>')
    for numer, krzywa in enumerate(krzyweArr):
        elementyArr.append(f'<polyline points="{lamana(krzywa["punktyArr"])}" fill="none" '
                           f'stroke="{KOLORY_ARR[numer]}" stroke-width="2" stroke-linejoin="round"/>')
    for numer, krzywa in enumerate(krzyweArr):
        elementyArr += [znacznik(na_x(x), na_y(y), numer) for x, y in krzywa["punktyArr"]]

    x_legendy = 16.0
    for numer, krzywa in enumerate(krzyweArr):
        elementyArr.append(znacznik(x_legendy + 6, 50, numer))
        elementyArr.append(napis(x_legendy + 18, 54.5, krzywa["nazwa"]))
        x_legendy += 40 + 7.5 * len(krzywa["nazwa"])
    if idealna:
        elementyArr.append(f'<line x1="{x_legendy:.1f}" x2="{x_legendy + 26:.1f}" y1="50" y2="50" '
                           f'stroke="{KOLOR_OPISU}" stroke-width="1.5" stroke-dasharray="6 4"/>')
        elementyArr.append(napis(x_legendy + 32, 54.5, idealna["nazwa"]))
    elementyArr.append("</svg>")
    plik_wykresu.write_text("\n".join(elementyArr), encoding="utf-8")


def przygotuj_krzywe(metrykiArr: List[Metryki], wersja: str, funkcja: str, nazwa_metryki: str) -> List[Krzywa]:
    pasujaceArr = [m for m in metrykiArr if (m["wersja"], m["funkcja"]) == (wersja, funkcja)]
    return [{
        "nazwa": f"n = {tysiacami(wymiar)}",
        "punktyArr": sorted((m["liczba_procesorow"], m[nazwa_metryki])  # type: ignore[literal-required]
                            for m in pasujaceArr if m["wymiar"] == wymiar),
    } for wymiar in sorted({m["wymiar"] for m in pasujaceArr})]


def narysuj_wszystkie_wykresy(folder: Path, metrykiArr: List[Metryki]) -> None:
    for funkcja in funkcje_testowe(metrykiArr):
        czasyArr = sorted((m["wymiar"], m["czas"]) for m in metrykiArr
                          if (m["wersja"], m["funkcja"]) == (WERSJA_SEKWENCYJNA, funkcja))
        narysuj_wykres(folder / nazwa_wykresu("czas", WERSJA_SEKWENCYJNA, funkcja),
                       f"Czas wersji sekwencyjnej, funkcja {funkcja}", "wymiar n", "T(n,1) [s]",
                       [{"nazwa": "wersja sekwencyjna", "punktyArr": czasyArr}])
    for wersja, funkcja in pary_wersja_funkcja(metrykiArr):
        przyspieszeniaArr = przygotuj_krzywe(metrykiArr, wersja, funkcja, "przyspieszenie")
        wydajnosciArr = przygotuj_krzywe(metrykiArr, wersja, funkcja, "wydajnosc_procent")
        procesoryArr = sorted({p for krzywa in przyspieszeniaArr for p, _ in krzywa["punktyArr"]})
        narysuj_wykres(folder / nazwa_wykresu("przyspieszenie", wersja, funkcja),
                       f"Przyspieszenie: wersja {wersja}, funkcja {funkcja}",
                       "liczba procesorów p", "S(n,p) = T(n,1) / T(n,p)",
                       przyspieszeniaArr,
                       {"nazwa": "ideał: S = p", "punktyArr": [(p, float(p)) for p in procesoryArr]})
        narysuj_wykres(folder / nazwa_wykresu("wydajnosc", wersja, funkcja),
                       f"Wydajność: wersja {wersja}, funkcja {funkcja}",
                       "liczba procesorów p", "S(n,p) / p · 100%",
                       wydajnosciArr,
                       {"nazwa": "ideał: 100%", "punktyArr": [(p, 100.0) for p in procesoryArr]})


# ==================== Start ====================


def przelicz(folder: Path) -> None:
    metrykiArr = policz_metryki(wczytaj_pomiary(folder / "pomiary.csv"))
    ostrzezeniaArr = znajdz_ostrzezenia(metrykiArr)
    zapisz_metryki(folder / "metryki.csv", metrykiArr)
    (folder / "wyniki.md").write_text(napisz_wyniki(metrykiArr, ostrzezeniaArr), encoding="utf-8")
    narysuj_wszystkie_wykresy(folder, metrykiArr)

    for ostrzezenie in ostrzezeniaArr:
        print(f"UWAGA: {ostrzezenie}")
    if not pary_wersja_funkcja(metrykiArr):
        print("Nie ma jeszcze wersji równoległych, więc jest tylko czas sekwencyjny, bez przyspieszeń.")
    print(f"Wyniki: {folder}")


def main(argumentyArr: List[str]) -> None:
    if len(argumentyArr) == 2 and argumentyArr[0] == "--przelicz":
        przelicz(Path(argumentyArr[1]))
        return
    if argumentyArr not in ([], ["--proba"]):
        sys.exit("Użycie: pomiary.py [--proba | --przelicz FOLDER]")
    if not (FOLDER_PROGRAMOW / WERSJA_SEKWENCYJNA).exists():
        sys.exit("Najpierw skompiluj programy poleceniem: make")

    czy_proba = argumentyArr == ["--proba"]
    data = datetime.datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
    folder = FOLDER_WYNIKOW / (f"proba_{data}" if czy_proba else data)
    folder.mkdir(parents=True)
    zmierz_wszystko(folder / "pomiary.csv",
                    WYMIARY_PROBNE_ARR if czy_proba else WYMIARY_ARR,
                    LICZBY_PROCESOROW_PROBNE_ARR if czy_proba else LICZBY_PROCESOROW_ARR,
                    1 if czy_proba else LICZBA_POWTORZEN)
    przelicz(folder)


if __name__ == "__main__":
    main(sys.argv[1:])
