# Stan i pamięć projektu

**English:** [PROJECT_STATUS.md](PROJECT_STATUS.md)

Ostatnia aktualizacja: **2026-12-07**  
Bieżący etap: **Etap 0 z 13 — kontrakt projektu, szkielet i linia bazowa jakości**  
Stan ogólny: **Etap 0 ukończony i zweryfikowany przez CI; oczekiwanie na zgodę użytkownika na Etap 1**

Ten plik jest trwałą pamięcią projektu w repozytorium. Aktualizuj go po każdym ukończonym zadaniu, blokadzie, decyzji wpływającej na realizację i zmianie etapu. Polska i angielska wersja muszą być równoważne.

## Wykonane

- [x] Zdefiniowano cel projektu, zasady architektury i 13 etapów realizacji.
- [x] Utworzono publiczne repozytorium GitHub: `rideee/hybrid-human-ai-2d`.
- [x] Dodano tekst GNU GPLv3, zapis `GPL-3.0-or-later` i identyfikatory SPDX.
- [x] Ustanowiono angielski domyślnym językiem dokumentacji z równoważną wersją polską.
- [x] Utworzono początkową konfigurację CMake i cel biblioteki statycznej `engine_core`.
- [x] Utworzono `engine_headless` z opcjami `--self-test`, `--version` i `--help`.
- [x] Dodano początkowy publiczny kontrakt wersji i ABI w `include/engine/core.h`.
- [x] Dodano definicje CTest i GitHub Actions dla MSVC, GCC i Clang.
- [x] Dodano zasady inżynierii, dokumentację architektury i ADR 0001.
- [x] Zdefiniowano zasady kontrolowanej pracy równoległej i obowiązkowej zgody użytkownika przed każdym nowym etapem.
- [x] Opublikowano wszystkie bieżące zmiany do `origin/main`.
- [x] GitHub Actions `47892618385` zakończyło się sukcesem dla commita `8e75d12`: Windows/MSVC, Linux/GCC i macOS/Clang zbudowały projekt i przeszły CTest.

## Niewykonane

- [ ] Lokalne buildy pozostają niedostępne, ponieważ na komputerze deweloperskim nie ma kompilatora C ani `nmake`; nie blokuje to zaakceptowanego zdalnego wyniku CI.
- [ ] Etapy 1–12 nie zostały rozpoczęte.
- [ ] Areny, pętla fixed-timestep, ECS, refleksja, JSON, diagnostyka, moduły gameplay, rendering, audio, edytor i produkcyjny pipeline zasobów nie są jeszcze zaimplementowane.

## Bieżące blokady

Nie ma pozostałej blokady odbioru Etapu 0. Lokalny kompilator C nadal jest niedostępny dla lokalnych buildów, ale pełna weryfikacja na trzech kompilatorach zakończyła się sukcesem w GitHub Actions.

## Następna proponowana czynność

Zapytać użytkownika: **„Czy zacząć Etap 1 z 13 — rdzeń, areny pamięci i deterministyczna pętla?”** Nie rozpoczynać przed uzyskaniem wyraźnej zgody.

## Rejestr etapów

| Etap | Nazwa | Stan |
|---|---|---|
| 0 | Kontrakty, szkielet i linia bazowa jakości | Ukończony; CI zaliczone na MSVC, GCC i Clang |
| 1 | Rdzeń, areny i deterministyczna pętla | Nierozpoczęty; wymaga zgody użytkownika |
| 2 | Diagnostyka, logi i profilowanie | Nierozpoczęty; wymaga zgody użytkownika |
| 3 | ECS, refleksja i deterministyczny JSON | Nierozpoczęty; wymaga zgody użytkownika |
| 4 | Zdarzenia, flagi świata, wejście i animacje | Nierozpoczęty; wymaga zgody użytkownika |
| 5 | Tilemapy, chunki, kolizje i nawigacja | Nierozpoczęty; wymaga zgody użytkownika |
| 6 | Zasoby, hot-reload i Save/Load | Nierozpoczęty; wymaga zgody użytkownika |
| 7 | Rendering, kamera i audio | Nierozpoczęty; wymaga zgody użytkownika |
| 8 | Fundament edytora i Command Bus | Nierozpoczęty; wymaga zgody użytkownika |
| 9 | Edytor map i dynamiczny Inspektor | Nierozpoczęty; wymaga zgody użytkownika |
| 10 | On-Demand Tooling i narzędzie wzorcowe | Nierozpoczęty; wymaga zgody użytkownika |
| 11 | Pipeline produkcyjny i vertical slice | Nierozpoczęty; wymaga zgody użytkownika |
| 12 | Dokumentacja końcowa i stabilizacja | Nierozpoczęty; wymaga zgody użytkownika |

## Historia realizacji

| Data | Commit | Rezultat |
|---|---|---|
| 2026-12-07 | `8672302` | Fundament Etapu 0, kontrakt rdzenia, CLI headless, konfiguracja testów i CI |
| 2026-12-07 | `f445876` | Publiczne repozytorium, GPL-3.0-or-later i dwujęzyczna dokumentacja |
| 2026-12-07 | `1279f0b` | Trwała dwujęzyczna pamięć projektu i protokół zatwierdzania etapów |
| 2026-12-07 | `8e75d12` | Zapis publikacji pamięci; CI `47892618385` zakończone później sukcesem na trzech kompilatorach |

## Procedura aktualizacji

Przy każdym zadaniu:

1. Zapisz istotne ukończone prace i nierozwiązane kwestie.
2. Odnotowuj dowody testów oddzielnie od implementacji; nigdy nie uznawaj testów w kolejce lub niedostępnych za zaliczone.
3. Zapisuj nowe blokady i usuwaj je dopiero po weryfikacji.
4. Po publikacji dodaj skrót commita.
5. Na początku etapu ogłoś **„Etap X z 13 — nazwa”**.
6. Po zakończeniu etapu podsumuj wynik i zapytaj **„Czy zacząć Etap X z 13?”** przed rozpoczęciem kolejnego.
7. Zaktualizuj obie wersje językowe w tym samym commicie.
