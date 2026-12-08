# Hybrid Human AI 2D

**English:** [README.md](README.md)

Modularny silnik gier 2D w C11 z deterministycznym rdzeniem, edytorem wizualnym i workflow LLM-First + Human-in-the-Loop.

Pełny cel, zakres i plan znajdują się w [CEL_PROJEKTU.md](CEL_PROJEKTU.md).

## Status projektu

**Oficjalne wydanie:** [v0.12.0](https://github.com/rideee/hybrid-human-ai-2d/releases/tag/v0.12.0), tag wskazuje zweryfikowany commit `5ad76eb`.

**Etapy 0–12 są ukończone i zweryfikowane**. Wersja `0.12.0` zapewnia deterministyczny rdzeń C11, edytor wizualny, produkcyjny pipeline zasobów, mierzony vertical slice i kompletną dwujęzyczną dokumentację użytkownika/LLM. Implementacja Etapu 12 przeszła CI `48033072819` na MSVC, GCC i Clang.

Raylib i Nuklear nie są wymagane do zbudowania rdzenia. Raylib 5.5 jest dołączony do repozytorium dla opcjonalnego celu platformowego, a cJSON 1.7.19 dla deterministycznego JSON.

**Grywalne demo:** Lantern Run to graficzna platformówka sterowana klawiaturą z kompletnym poziomem, przeciwnikiem, Save/Load checkpointu, przełącznikiem/bramą, oryginalnymi zasobami i buildem Release z paczki. Zobacz [przewodnik Lantern Run](docs/PLAYABLE_DEMO.pl.md); pierwotny headlessowy vertical slice pozostaje testem regresyjnym.

## Dokumentacja

| English | Polski | Zawartość |
|---|---|---|
| [Project status](PROJECT_STATUS.md) | [Stan projektu](PROJECT_STATUS.pl.md) | Trwała pamięć, wykonane prace, blokady i następne działania |
| [Project goal](PROJECT_GOAL.md) | [Cel projektu](CEL_PROJEKTU.md) | Wizja, zasady architektury, etapy i kryteria odbioru |
| [Web editor plan](docs/WEB_EDITOR_PLAN.md) | [Plan edytora webowego](docs/WEB_EDITOR_PLAN.pl.md) | Ośmioetapowa migracja edytora orkiestrowanego przez LLM |
| [Web editor guide](docs/WEB_EDITOR.md) | [Przewodnik edytora webowego](docs/WEB_EDITOR.pl.md) | Uruchomienie lokalne, przekazanie LLM, API, bezpieczeństwo i zakres Etapu 1 |
| [Playable demo plan](docs/PLAYABLE_DEMO_PLAN.md) | [Plan grywalnego demo](docs/PLAYABLE_DEMO_PLAN.pl.md) | Sześcioetapowy kamień milowy platformówki i kryteria odbioru gameplayu |
| [Lantern Run guide](docs/PLAYABLE_DEMO.md) | [Przewodnik Lantern Run](docs/PLAYABLE_DEMO.pl.md) | Sterowanie, lokalna rozgrywka, archiwum produkcyjne i weryfikacja |
| [Agent guidelines](docs/AGENTS.en.md) | [Zasady agentów](docs/AGENTS.md) | Reguły inżynierii i pracy z LLM |
| [Architecture](docs/ARCHITECTURE.en.md) | [Architektura](docs/ARCHITECTURE.md) | Granice modułów, cele builda i determinizm |
| [API reference](docs/API_REFERENCE.md) | [Dokumentacja API](docs/API_REFERENCE.pl.md) | Własność aren, kontrakty rdzenia i wartości stanu |
| [Tool creation guide](docs/TOOL_CREATION_GUIDE.md) | [Tworzenie narzędzi](docs/TOOL_CREATION_GUIDE.pl.md) | EditorTool, Command Bus, gizmos, JSON i testy |
| [Production pipeline](docs/PRODUCTION_PIPELINE.md) | [Pipeline produkcyjny](docs/PRODUCTION_PIPELINE.pl.md) | Dev/Release, pakowanie, demo i pomiary |
| [Data formats](docs/DATA_FORMATS.md) | [Formaty danych](docs/DATA_FORMATS.pl.md) | Archiwa binarne, mapy i zapisy |
| [LLM engine manual](docs/LLM_ENGINE_MANUAL.md) | [Podręcznik LLM](docs/LLM_ENGINE_MANUAL.pl.md) | Kontrakty rozwoju i implementacji |
| [User/LLM workflow](docs/USER_LLM_WORKFLOW.md) | [Workflow użytkownika i LLM](docs/USER_LLM_WORKFLOW.pl.md) | Prompt startowy, odbiór i build |
| [ADR 0001](docs/adr/0001-technology-foundation.md) | [ADR 0001](docs/adr/0001-fundament-technologiczny.md) | Decyzja o fundamencie technologicznym |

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

### Workflow dla Visual Studio 2022

Po zainstalowaniu Visual Studio 2022 Build Tools i CMake 3.25 lub nowszego oraz udostępnieniu `cmake`/`ctest` w `PATH` cały proces konfiguracji, kompilacji i testowania wymaga jednego polecenia:

```sh
# Debug: wszystkie cele, Raylib, edytor i wszystkie 18 testów
cmake --workflow --preset vs2022-debug

# Release: gra bez edytora, pakowanie zasobów i testy produkcyjne
cmake --workflow --preset vs2022-release

# Lantern Run: graficzny Release bez edytora i testy paczki zasobów
cmake --workflow --preset vs2022-platformer-release
```

Pliki generowane trafiają do `build/vs2022-debug/`, `build/vs2022-release/` i `build/vs2022-platformer-release/`.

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
- Zmiany są weryfikowane, commitowane i wysyłane do publicznego repozytorium GitHub.

## Licencja

Copyright (C) 2026 Michał Kątnik i współtwórcy.

Hybrid Human AI 2D jest wolnym oprogramowaniem: możesz je rozpowszechniać i modyfikować na warunkach **Powszechnej Licencji Publicznej GNU opublikowanej przez Free Software Foundation — w wersji 3 tej Licencji lub, według Twojego wyboru, dowolnej nowszej wersji**.

Program jest rozpowszechniany z nadzieją, że będzie użyteczny, ale BEZ ŻADNEJ GWARANCJI; nie udziela się nawet dorozumianej gwarancji PRZYDATNOŚCI HANDLOWEJ ani PRZYDATNOŚCI DO OKREŚLONEGO CELU. Pełny tekst licencji znajduje się w pliku [LICENSE](LICENSE).

Identyfikator SPDX: `GPL-3.0-or-later`.
