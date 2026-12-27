# make         - kompiluje wszystkie wersje do folderu build/
# make pomiary - kompiluje i robi pełne pomiary (długo!)
# make proba   - to samo na malutkich rozmiarach, do sprawdzenia, czy działa
# make czysto  - usuwa folder build/

KOMPILATOR = gcc
# -flto pozwala optymalizować małe funkcje między plikami.
FLAGI = -std=gnu11 -O2 -flto -Wall -Wextra -Iwspolne

WSPOLNE_KODY = $(wildcard wspolne/*.c)
WSPOLNE_NAGLOWKI = $(wildcard wspolne/*.h)

# Każdy z dwóch branchy może zawierać tylko jedną wersję równoległą.
ROWNOLEGLE = $(basename $(notdir $(wildcard watki/watki.c procesy/procesy.c)))
wszystko: build/sekwencyjny $(addprefix build/,$(ROWNOLEGLE))

build/sekwencyjny: sekwencyjny/sekwencyjny.c $(WSPOLNE_KODY) $(WSPOLNE_NAGLOWKI)
	mkdir -p build
	$(KOMPILATOR) $(FLAGI) -o $@ $< $(WSPOLNE_KODY) -lm

build/watki: FLAGI += -pthread
build/watki: watki/watki.c
build/procesy: procesy/procesy.c
build/watki build/procesy: rownolegle/obliczenia.c rownolegle/obliczenia.h $(WSPOLNE_KODY) $(WSPOLNE_NAGLOWKI)
	mkdir -p build
	$(KOMPILATOR) $(FLAGI) -Irownolegle -o $@ $(filter %.c,$^) -lm

pomiary: wszystko
	python3 pomiary/pomiary.py

proba: wszystko
	python3 pomiary/pomiary.py --proba

czysto:
	rm -rf build

.PHONY: wszystko pomiary proba czysto
