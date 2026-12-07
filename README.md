# Hybrid Human AI 2D

Modularny silnik gier 2D w C11 z deterministycznym rdzeniem, edytorem wizualnym i workflow LLM-First + Human-in-the-Loop.

Pełny cel, zakres i plan znajdują się w [CEL_PROJEKTU.md](CEL_PROJEKTU.md).

## Status

Trwa **Etap 0 — kontrakt projektu, szkielet i linia bazowa jakości**. Aktualne źródła zawierają bibliotekę `engine_core`, kontrakt wersji oraz wykonywalny walidator `engine_headless`.

Kolejne moduły będą dodawane zgodnie z etapami w planie. Edytor, Raylib, Nuklear i cJSON nie są jeszcze wymagane do zbudowania rdzenia.

## Wymagania

- CMake 3.20 lub nowszy;
- kompilator C11: GCC, Clang albo MSVC;
- Git.

## Budowanie i testy

```sh
cmake -S . -B build -DENGINE_BUILD_HEADLESS=ON -DENGINE_BUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Uruchomienie walidatora:

```sh
./build/engine_headless --self-test
./build/engine_headless --version
```

W buildach wielokonfiguracyjnych plik wykonywalny może znajdować się w `build/Debug/`.

## Zasady rozwoju

- Najpierw przeczytaj `docs/AGENTS.md` i `docs/ARCHITECTURE.md`.
- Jedna zmiana odpowiada jednemu celowi i zawiera testy oraz dokumentację.
- Publiczne kontrakty API znajdują się wyłącznie w `include/engine/`.
- Rdzeń nie zależy od GUI, Raylib ani systemu okien.
- Wszystkie zmiany są weryfikowane lokalnie, commitowane i wysyłane do prywatnego repozytorium GitHub.
