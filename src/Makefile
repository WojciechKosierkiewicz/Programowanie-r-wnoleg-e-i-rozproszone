# make         - kompiluje wszystkie wersje do folderu build/
# make pomiary - kompiluje i robi pełne pomiary (długo!)
# make proba   - to samo na malutkich rozmiarach, do sprawdzenia, czy działa
# make czysto  - usuwa folder build/

KOMPILATOR = gcc
# -flto pozwala optymalizować małe funkcje między plikami.
FLAGI = -std=gnu11 -O2 -flto -Wall -Wextra -Iwspolne

WSPOLNE_KODY = $(wildcard wspolne/*.c)
WSPOLNE_NAGLOWKI = $(wildcard wspolne/*.h)

# Nową wersję trzeba dopisać tutaj...
wszystko: build/sekwencyjny

# ...i dodać dla niej taką regułę (wątki potrzebują jeszcze flagi -pthread).
build/sekwencyjny: sekwencyjny/sekwencyjny.c $(WSPOLNE_KODY) $(WSPOLNE_NAGLOWKI)
	mkdir -p build
	$(KOMPILATOR) $(FLAGI) -o $@ $< $(WSPOLNE_KODY) -lm

pomiary: wszystko
	python3 pomiary/pomiary.py

proba: wszystko
	python3 pomiary/pomiary.py --proba

czysto:
	rm -rf build

.PHONY: wszystko pomiary proba czysto
