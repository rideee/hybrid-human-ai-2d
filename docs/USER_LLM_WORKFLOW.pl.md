# Workflow użytkownika i LLM

**English:** [USER_LLM_WORKFLOW.md](USER_LLM_WORKFLOW.md)

## Obowiązki człowieka

Wyznacz jeden mierzalny cel, przekaż ograniczenia i zasoby, zatwierdzaj przejścia etapów oraz oceniaj zachowanie, a nie wygenerowany opis. Każde istotne zadanie powinno wskazywać dane i kryterium odbioru. Nie zatwierdzaj etapu, gdy wymagane CI jest czerwone lub w toku.

## Prompt startowy

```text
Przeczytaj PROJECT_STATUS.pl.md, docs/LLM_ENGINE_MANUAL.pl.md, istotne nagłówki publiczne,
implementacje i testy. Zaimplementuj <jeden atomowy cel>. Zachowaj C11, własność aren,
stabilną kolejność symulacji i niezależność Release od edytora. Dodaj testy regresji,
zaktualizuj dokumentację angielską/polską i pamięć projektu, następnie zbuduj i uruchom testy.
Oddziel dowody od blokad. Zcommituj i wyślij zweryfikowaną zmianę.
```

Dla komponentu podaj pola, zakresy, arenę właściciela i serializację/edytowalność. Dla narzędzia podaj dane projektu, workflow GUI, jednostkę Undo/Redo, zachowanie PLAY i przypadki headless. Dla błędu przekaż wejście i oczekiwany rezultat; zażądaj testu regresji przed poprawką.

## Cykl pracy

1. **Inspekcja:** agent czyta aktualną pamięć i dokładne kontrakty; nie zgaduje API.
2. **Implementacja:** najmniejsza spójna zmiana kodu i testów, bez pobocznych refaktoryzacji.
3. **Weryfikacja lokalna lub zdalna:** czysty build, ostrzeżenia jako błędy, pełny CTest i produkcyjny Release.
4. **Dokumentacja:** równoważne aktualizacje angielskie/polskie, także wersji danych.
5. **Publikacja:** atomowy commit wysłany do `main`; bez binariów i tymczasowych logów.
6. **Odbiór:** zielone CI trafia do pamięci projektu. Użytkownik zatwierdza kolejny etap.

## Budowanie przez użytkownika

Zainstaluj CMake 3.20+, Git i GCC, Clang albo MSVC. Użyj poleceń z `LLM_ENGINE_MANUAL.pl.md`. Dla edytora wizualnego skonfiguruj `-DENGINE_WITH_RAYLIB=ON -DENGINE_DEVELOPER=ON` i uruchom `engine_editor`. Na maszynie headless pozostaw Raylib OFF. Edycję mapy, manifest, pakowanie i Release opisuje `PRODUCTION_PIPELINE.pl.md`.

## Checklist odbioru

- Żądane zachowanie i ścieżki błędów są obsłużone.
- Stare istotne testy i nowe regresje przechodzą.
- MSVC, GCC i Clang kompilują z ostrzeżeniami jako błędami.
- `engine_game` działa z archiwum bez roboczych plików edytora.
- Czas życia pamięci i deterministyczna kolejność są opisane, gdy istotne.
- Obie wersje dokumentacji i pamięci projektu są zgodne.
- Repozytorium jest czyste po commit/push, a ID CI jest zapisane.

## Eskalacja

Przy sprzecznych wymaganiach zatrzymaj się i zapytaj przed wyborem publicznego kontraktu. Przy czerwonym CI zachowaj dowód, usuń przyczynę i ponów; nigdy nie osłabiaj testu tylko dla zielonego wyniku. Brak lokalnych narzędzi nie unieważnia zdalnego CI, ale trzeba jawnie wskazać źródło weryfikacji.
