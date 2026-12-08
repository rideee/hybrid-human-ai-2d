# Stan i pamięć projektu

**English:** [PROJECT_STATUS.md](PROJECT_STATUS.md)

Ostatnia aktualizacja: **2026-12-08**
Bieżący etap: **Etap 2 z 8 edytora webowego zaimplementowany i zweryfikowany lokalnie; Etap 3 oczekuje na zgodę**

Stan ogólny: **Silnik `v0.12.0` wydany; grywalne demo Lantern Run zaimplementowane z lokalną weryfikacją Debug/Release**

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
- [x] Zaimplementowano areny Persistent, Level i podwójnie buforowaną Scratch z kontrolą wyrównania i pojemności.
- [x] Zaimplementowano `EngineContext`, ręczne stałe ticki, pracę na wstrzykniętym zegarze, limit czasu klatki, interpolację i zamykanie.
- [x] Dodano testy headless kontraktów aren, przełączania scratch, 1000 ticków, zegara i deterministycznego odtwarzania.
- [x] GitHub Actions `47894858418` przeszło dla commita `0e6da01` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie testy pamięci i determinizmu.
- [x] Zaimplementowano bufor pierścieniowy o stałej pojemności, kontekst źródła, filtrowanie poziomów i asercje kontekstowe.
- [x] Zaimplementowano sześć sekcji profilowania i pomiary `frame`/`systems` w każdym ticku silnika.
- [x] Dodano testy diagnostyki headless i dwujęzyczną dokumentację API.
- [x] GitHub Actions `47899222782` przeszło dla commita `066aaab` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie testy diagnostyki.
- [x] Zaimplementowano Sparse Set ECS na arenie z generacjami encji i swap-remove.
- [x] Dodano deskryptory refleksji i ścisły deterministyczny JSON z cJSON 1.7.19.
- [x] Dodano testy ECS, round-trip, deterministycznego zapisu i błędnych danych oraz dwujęzyczną dokumentację API.
- [x] GitHub Actions `47901108933` przeszło dla commita `718da77` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie testy ECS i JSON.
- [x] Dodano ręczne uruchamianie CI po tym, jak GitHub nie utworzył uruchomień dla push; pierwsze ręczne uruchomienie zakończyło się błędem startu bez zadań, a ponowienie przeszło.
- [x] Zaimplementowano zdarzenia FIFO o stałej pojemności i stabilnych sekwencjach oraz 256-bitowe flagi świata.
- [x] Zaimplementowano mapowanie akcji logicznych, bufor wejścia, Coyote Time oraz nagrywanie/odtwarzanie wejścia na arenie.
- [x] Zaimplementowano stany i przejścia animacji z LOOP, ONCE, PING_PONG i unikalnymi zdarzeniami oznaczonych klatek.
- [x] Dodano testy determinizmu i granic gameplay oraz dwujęzyczną dokumentację API.
- [x] GitHub Actions `47906005695` przeszło dla commita `5473a3c` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie testy gameplay.
- [x] Usunięto problemy ze zgodnością typów i izolacją testów wykryte przez wcześniejsze CI Etapu 4.
- [x] Zaimplementowano pięciowarstwowe tilemapy z chunkami, autotiling 4/8 sąsiadów, maski i ścisłe wczytywanie map JSON.
- [x] Zaimplementowano Spatial Hash Grid, AABB/MTV, ruch po one-way i slopes 45° oraz raycasty kafli.
- [x] Zaimplementowano deterministyczne czterokierunkowe A*, walidację checkpointów/wyjścia i dwujęzyczną dokumentację API.
- [x] Dodano testy headless tilemap, fizyki, nawigacji, błędnego JSON i nieosiągalnego wyjścia.
- [x] GitHub Actions `47913863143` przeszło dla commita `0ee41f5` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie testy tilemap, fizyki i nawigacji.
- [x] Poprawiono skanowanie kafli pod spadającym AABB i geometryczne oczekiwania testów podczas weryfikacji CI.
- [x] Zaimplementowano generacyjne typowane uchwyty zasobów, współdzielenie ścieżek, liczniki referencji i zwalnianie sceny.
- [x] Zaimplementowano deweloperski hot-reload tekstur, audio, tilesetów i JSON bez unieważniania uchwytów.
- [x] Zaimplementowano Save/Load stanu dynamicznego z wersjami, CRC32, atomową podmianą i jawnymi migracjami.
- [x] Dodano testy round-trip, uszkodzeń, starych uchwytów, migracji i hot-reload oraz dwujęzyczną dokumentację.
- [x] GitHub Actions `47920999329` przeszło dla commita `b4998ea` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie testy zasobów i Save/Load.
- [x] Poprawiono przenośne wyrównanie i zgodność ostrzeżeń CRT z MSVC podczas weryfikacji CI.
- [x] Zaimplementowano stabilny batching sprite’ów i kafli atlasu według Z/tekstury, interpolację, culling i pomiar draw calls.
- [x] Zaimplementowano wygładzanie, deadzone, clamp, deterministyczny shake, parallaksę i konwersję screen-to-world kamery.
- [x] Zaimplementowano głosy PCM o stałej pojemności, grupy MUSIC/SFX/UI, głośność, miksowanie mono/stereo, pętle, saturację i zatrzymywanie sceny.
- [x] Dołączono Raylib 5.5 i nieprzezroczysty opcjonalny adapter platformy dla tekstur, dźwięków i strumieniowanej muzyki z rejestru zasobów.
- [x] Dodano testy render/audio headless i kompilację opcjonalnego adaptera w CI.
- [x] GitHub Actions `47925837695` przeszło dla commita `e4eeb85` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie dziewięć testów i kompilację adaptera Raylib.
- [x] Poprawiono metadane pakietu dostawcy, zależność nagłówka kamery i test offsetów batchy uwzględniający culling podczas weryfikacji CI.
- [x] Zaimplementowano historię Command Bus o stałej pojemności, obcinanie gałęzi, Do/Undo/Redo kafli i stan edytora niezależny od GUI.
- [x] Zaimplementowano tryby EDIT/PLAY/PAUSE/Step z przywracaniem migawki dynamicznej sceny, selekcję encji/kafli i pięć overlayów debugowania.
- [x] Zaimplementowano deterministyczny JSON projektu oparty na refleksji i atomowy zapis edytora.
- [x] Dodano `engine_editor` Nuklear/Raylib ze sceną, Inspectorem, kontrolą trybów, pędzlami i zapisem.
- [x] Dodano cel `engine_game` bez edytora, kontrolę Release w CI i testy edytora headless.
- [x] GitHub Actions `47930332770` przeszło dla commita `f14ced7` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie dziesięć testów, build edytora Nuklear i Release gry bez edytora.
- [x] Poprawiono przenośne kontrakty edytora, izolację ostrzeżeń zależności i prywatne linkowanie STB podczas weryfikacji CI.
- [x] Zaimplementowano pojedynczy, prostokątny, flood-fill, gumkę, pipetę i prefaby jako odwracalne operacje mapy; flood-fill jest jedną komendą.
- [x] Dodano edycję wszystkich warstw, triggerów, właściwości kafli, deterministyczny round-trip pełnej mapy i odświeżanie autotilingu/chunków.
- [x] Zaimplementowano refleksyjny Inspector dla wszystkich typów pól, limitów, komponentów i usuwania encji z dokładnym przywracaniem ECS.
- [x] GitHub Actions `48012754075` przeszło dla commita `96a0ea9` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie jedenaście testów, build edytora i Release gry.
- [x] Zaimplementowano `EditorTool`, kontekst narzędzi, gizmos i rejestr o stałej pojemności z rejestracją, odwrotnym shutdown i ponowną inicjalizacją.
- [x] Dodano `tool_trigger_switch.c` ze stabilnymi ID, Undo/Redo relacji, walidacją ECS, deterministycznym/atomowym JSON i wykonaniem flag/bram w PLAY.
- [x] Zintegrowano panel trigger_switch z Nuklear i dodano dwujęzyczny przewodnik tworzenia narzędzi.
- [x] GitHub Actions `48018978321` przeszło dla commita `85bb871` na Windows/MSVC, Linux/GCC i macOS/Clang, w tym wszystkie dwanaście testów, build edytora i Release gry.

- [x] Zaimplementowano wersjonowany deterministyczny writer/reader `HHA2PAK1`, CRC32, walidację ścieżek, współdzielenie zasobów i izolację hot-reload.
- [x] Dodano `engine_pack`, manifest/zasoby demo, 180-tickowy vertical slice bez edytora, osiągalność mapy, Save/Load, pomiary faz/pamięci/draw calls w JSON i produkcyjne fixtures CTest.
- [x] Dodano dwujęzyczną dokumentację pipeline, formatów danych i API wersji `0.12.0`.

- [x] GitHub Actions `48027327988` przeszło dla commita `de23d8b` na MSVC, GCC i Clang: wszystkie 15 testów, build edytora, pakowanie Release i wykonanie vertical slice z archiwum.

- [x] Dodano dwujęzyczne podręczniki LLM/użytkownika, prompty startowe, workflow odbioru, pełne pokrycie nazw API, schematy danych i zaktualizowaną architekturę/zasady agentów.
- [x] Potwierdzono 0 nieudokumentowanych nazw funkcji i 0 uszkodzonych odnośników w 26 plikach Markdown; zapisano próbę wdrożenia komponentu/systemu/testu/narzędzia i ograniczenie braku niezależnej sesji.
- [x] GitHub Actions `48033072819` przeszło dla commita `ef10a05` na MSVC, GCC i Clang: wszystkie 15 testów, build edytora i wykonanie Release z archiwum.

- [x] Opublikowano tag annotowany `v0.12.0` na `5ad76eb` i publiczne wydanie GitHub ID `473530364` z dwujęzycznymi notatkami.
- [x] Umożliwiono lokalne buildy przez Visual Studio 2022 Build Tools, MSVC, CMake/CTest i Ninja na komputerze deweloperskim.
- [x] Zaliczono lokalną linię bazową MSVC: Debug z Raylib/edytorem i wszystkie 15 testów oraz Release bez edytora z oboma testami produkcyjnymi.
- [x] Dodano presety workflow CMake `vs2022-debug` i `vs2022-release` do lokalnej konfiguracji, kompilacji i testów jednym poleceniem oraz dwujęzyczne instrukcje README.
- [x] Zweryfikowano oba workflow od czystych katalogów builda na lokalnym MSVC: wszystkie 15 testów Debug i oba testy produkcyjne Release zaliczone.
- [x] Zdefiniowano osobny sześcioetapowy kamień milowy grywalnej platformówki w `docs/PLAYABLE_DEMO_PLAN.pl.md` i wersji angielskiej, obejmujący runtime interaktywny, gameplay gracza/przeciwnika, zapisy checkpointów, oprawę, pakiet produkcyjny i odbiór wydania.
- [x] Zaimplementowano Lantern Run w `game/platformer/`: wspólny deterministyczny gameplay, graficzny runtime Raylib, sterowanie klawiaturą, kompletny poziom, pułapki, przeciwnik patrol/stomp, checkpoint, przełącznik/brama, wyjście i wersjonowany Save/Load.
- [x] Dodano oryginalną proceduralną grafikę/audio, dwujęzyczną dokumentację gameplayu/zasobów, `play_demo.bat` i dedykowany workflow `vs2022-platformer-release` korzystający podczas uruchomienia wyłącznie z paczki zasobów.
- [x] Dodano skoncentrowane testy platformówki: deterministyczny replay, pełne przejście bota bez śmierci, skok/stomp/cel/ukończenie, round-trip zapisu checkpointu, odrzucenie uszkodzonego zapisu i walidację mapy z paczki.
- [x] Zweryfikowano lokalne graficzne uruchomienia dymne Debug i Release, start Release z paczki oraz wszystkie trzy testy platformówki w obu konfiguracjach.
- [x] Naprawiono tłumaczenie strzałek Raylib wykryte przez Clang; GitHub Actions `48065286772` przeszło dla `d0d8b97` na MSVC, GCC i Clang ze wszystkimi 18 testami.
- [x] Uruchomiono lokalnie graficzny edytor, wykryto i naprawiono niewidoczne napisy Nuklear przez renderowanie warstwy tekstu w Raylib; zweryfikowano zrzutami scenę, toolbar, Inspector i kliknięcie Select player.
- [x] Po poprawce backendu GUI wszystkie trzy lokalne testy edytora headless zakończyły się sukcesem; interaktywny edytor pozostał uruchomiony do odbioru przez użytkownika.
- [x] Uzgodniono architekturę lokalnego edytora webowego React/TypeScript/Node: pełny zakres edycji, wspólne JSON z C, automatyczna synchronizacja, orkiestracja narzędzi przez LLM, PL/EN i usunięcie Nukleara po równoważności.
- [x] Zapisano kompletny ośmioetapowy plan w `docs/WEB_EDITOR_PLAN.pl.md` i równoważnej wersji angielskiej, z kontraktami, bezpieczeństwem, testami i kryteriami odbioru.
- [x] Zaimplementowano Etap 1 edytora webowego w `editor/`: szkielet React/TypeScript/Vite, lokalne API Node, wspólny protokół, bezpieczny dostęp do JSON, deterministyczny atomowy zapis, revision SHA-256, przekazywanie narzędzi przez LLM, aktywność SSE, responsywny UI PL/EN i działający przykład CLI.
- [x] Zweryfikowano Etap 1 lokalnie: 6/6 testów serwera, produkcyjny build TypeScript/Vite, ESLint, 0 podatności npm audit, rzeczywiste w przeglądarce zapis/odczyt/nawigacja/PL-EN/przekazanie LLM bez błędów JavaScript oraz produkcyjne uruchomienie API i zasobów statycznych. Dodano dwujęzyczne `docs/WEB_EDITOR.md` i `docs/WEB_EDITOR.pl.md`.
- [x] Zaimplementowano Etap 2 edytora webowego: Canvas 2D z cullingiem, pan/zoom/siatkę/chunki, kompaktowy schemat Lantern Run i pięć warstw C, widoczność warstw, wszystkie sześć pędzli, właściwości kafli, autotiling, 50-krokowy Command Bus z dokładnym Undo/Redo, skróty, fallback JSON, przykłady wioski/warstw i współrzędne podświetlenia LLM.
- [x] Zweryfikowano Etap 2 lokalnie: 15/15 testów edytora, rzeczywiste w przeglądarce ołówek/prostokąt/Undo/Redo/zapis, kontrola wizualna 1600×960, przekazanie wioski LLM i 7/7 skoncentrowanych testów C na edytowanym zapisanym poziomie Lantern Run. Następnie przywrócono oryginalny poziom. Etap 2 oczekuje na akceptację; Etap 3 nie został rozpoczęty.

## Niewykonane

- [ ] Nie pozostały pierwotne etapy silnika ani zadania wydania `v0.12.0`.
- [ ] Implementacja i techniczna weryfikacja Lantern Run są ukończone; pozostał odbiór rozgrywki przez człowieka i opcjonalne wydanie demo po akceptacji.
- [ ] Etapy 1–2 edytora webowego są zaimplementowane i zweryfikowane lokalnie, ale oczekują na akceptację użytkownika. Etapy 3–8 nie zostały rozpoczęte; pozostałe prace i odbiór opisuje `docs/WEB_EDITOR_PLAN.pl.md`.

## Bieżące blokady

Nie pozostały blokady implementacji, odbioru etapu ani lokalnej weryfikacji. Testy lokalne są podstawą każdego etapu; pełne CI na MSVC, GCC i Clang uruchamiamy przed releasem lub przy konkretnej potrzebie.

## Następna proponowana czynność

Po zgodzie użytkownika rozpocząć **Etap 3 z 8 edytora webowego — Scena, encje, Inspector i prefaby** według `docs/WEB_EDITOR_PLAN.pl.md`. Odbiór rozgrywki Lantern Run pozostaje osobnym otwartym zadaniem.

## Rejestr etapów

| Etap | Nazwa | Stan |
|---|---|---|
| 0 | Kontrakty, szkielet i linia bazowa jakości | Ukończony; CI zaliczone na MSVC, GCC i Clang |
| 1 | Rdzeń, areny i deterministyczna pętla | Ukończony; CI zaliczone na MSVC, GCC i Clang |
| 2 | Diagnostyka, logi i profilowanie | Ukończony; CI zaliczone na MSVC, GCC i Clang |
| 3 | ECS, refleksja i deterministyczny JSON | Ukończony; CI `47901108933` zaliczone na MSVC, GCC i Clang |
| 4 | Zdarzenia, flagi świata, wejście i animacje | Ukończony; CI `47906005695` zaliczone na MSVC, GCC i Clang |
| 5 | Tilemapy, chunki, kolizje i nawigacja | Ukończony; CI `47913863143` zaliczone na MSVC, GCC i Clang |
| 6 | Zasoby, hot-reload i Save/Load | Ukończony; CI `47920999329` zaliczone na MSVC, GCC i Clang |
| 7 | Rendering, kamera i audio | Ukończony; CI `47925837695` zaliczone na MSVC, GCC i Clang |
| 8 | Fundament edytora i Command Bus | Ukończony; CI `47930332770` zaliczone na MSVC, GCC i Clang |
| 9 | Edytor map i dynamiczny Inspektor | Ukończony; CI `48012754075` zaliczone na MSVC, GCC i Clang |
| 10 | On-Demand Tooling i narzędzie wzorcowe | Ukończony; CI `48018978321` zaliczone na MSVC, GCC i Clang |
| 11 | Pipeline produkcyjny i vertical slice | Ukończony; CI `48027327988` zaliczone na MSVC, GCC i Clang |
| 12 | Dokumentacja końcowa i stabilizacja | Ukończony; CI `48033072819` zaliczone na MSVC, GCC i Clang |

## Historia realizacji

| Data | Commit | Rezultat |
|---|---|---|
| 2026-12-07 | `8672302` | Fundament Etapu 0, kontrakt rdzenia, CLI headless, konfiguracja testów i CI |
| 2026-12-07 | `f445876` | Publiczne repozytorium, GPL-3.0-or-later i dwujęzyczna dokumentacja |
| 2026-12-07 | `1279f0b` | Trwała dwujęzyczna pamięć projektu i protokół zatwierdzania etapów |
| 2026-12-07 | `8e75d12` | Zapis publikacji pamięci; CI `47892618385` zakończone później sukcesem na trzech kompilatorach |
| 2026-12-07 | `f2da15a` | Odbiór Etapu 0 zapisany po zweryfikowanym CI |
| 2026-12-07 | `0e6da01` | Etap 1: areny, deterministyczna pętla, dokumentacja API i testy headless; CI `47894858418` zaliczone |
| 2026-12-07 | `76bd653` | Zapisano odbiór Etapu 1 |
| 2026-12-07 | `066aaab` | Etap 2: diagnostyka, profilowanie, testy i dwujęzyczne API; CI `47899222782` zaliczone |
| 2026-12-07 | `2bc836c` | Zapisano odbiór Etapu 2 |
| 2026-12-07 | `aaca7f5` | Etap 3: ECS, refleksja, deterministyczny JSON, testy i dwujęzyczna dokumentacja API |
| 2026-12-07 | `718da77` | Dodano ręczne uruchamianie CI; uruchomienie `47901108933` zaliczone na trzech kompilatorach |
| 2026-12-07 | `586cb07` | Zapisano odbiór Etapu 3 |
| 2026-12-07 | `d0a6a31` | Etap 4: zdarzenia, flagi świata, wejście, animacje, testy i dwujęzyczna dokumentacja API |
| 2026-12-07 | `43ca01b` | Poprawka ostrzeżeń granic wejścia |
| 2026-12-07 | `7d51fc9` | Pełna inicjalizacja stanu testu replay |
| 2026-12-07 | `5473a3c` | Izolacja testu pojemności zdarzeń; CI `47906005695` zaliczone na trzech kompilatorach |
| 2026-12-07 | `6e01098` | Zapisano odbiór Etapu 4 |
| 2026-12-07 | `a10f61e` | Etap 5: tilemapy, kolizje, nawigacja, testy i dwujęzyczna dokumentacja API |
| 2026-12-07 | `0ee41f5` | Końcowe poprawki fizyki i testów Etapu 5; CI `47913863143` zaliczone na trzech kompilatorach |
| 2026-12-07 | `622c324` | Zapisano odbiór Etapu 5 |
| 2026-12-07 | `d9d6229` | Etap 6: zasoby, hot-reload, wersjonowane zapisy, testy i dwujęzyczna dokumentacja API |
| 2026-12-07 | `b4998ea` | Końcowe przenośne poprawki zasobów/zapisów; CI `47920999329` zaliczone na trzech kompilatorach |
| 2026-12-07 | `607aa64` | Etap 7: rendering, kamera, audio, adapter Raylib, testy i dwujęzyczna dokumentacja |
| 2026-12-07 | `e4eeb85` | Końcowe poprawki CI Etapu 7; uruchomienie `47925837695` zaliczone na trzech kompilatorach |
| 2026-12-07 | `7372ac7` | Etap 8: fundament edytora, Command Bus, edytor Nuklear, testy i dwujęzyczna dokumentacja |
| 2026-12-07 | `f14ced7` | Końcowe poprawki przenośności/linkowania Etapu 8; CI `47930332770` zaliczone na trzech kompilatorach |
| 2026-12-08 | `463ee67` | Etap 9: pędzle mapy, pełny zapis mapy, refleksyjny Inspector, operacje ECS i testy headless |
| 2026-12-08 | `a49703a` | Poprawiono inicjalizację granic pędzla i oczekiwania testu prefabu po CI |
| 2026-12-08 | `96a0ea9` | Naprawiono przywracanie kolejności swap-remove w Undo encji; CI `48012754075` zaliczone na trzech kompilatorach |
| 2026-12-08 | `07770c3` | Etap 10: EditorTool, rejestr, trigger_switch, panel, testy PLAY i walidacja JSON |
| 2026-12-08 | `85bb871` | Dwujęzyczny przewodnik narzędzi i regresja self-retrigger; CI `48018978321` zaliczone na trzech kompilatorach |

| 2026-12-08 | `de23d8b` | Etap 11: archiwa, vertical slice, pomiary i dwujęzyczna dokumentacja produkcji; CI `48027327988` zaliczone |

| 2026-12-08 | `ef10a05` | Etap 12: dwujęzyczne podręczniki, pełny indeks API/danych, architektura i walidacja dokumentacji; CI `48033072819` zaliczone |
| 2026-12-08 | `a70c161` | Lokalna weryfikacja MSVC i jednopoleceniowe workflow Visual Studio 2022 Debug/Release; lokalnie zaliczono 15 testów Debug i 2 produkcyjne Release |
| 2026-12-08 | `567829b` | Dwujęzyczny sześcioetapowy plan grywalnego demo platformowego i protokół odbioru kamienia milowego |
| 2026-12-08 | `7d91303` | Grywalne demo Lantern Run, oryginalne zasoby, workflow produkcyjny, testy, launcher i dwujęzyczna dokumentacja |
| 2026-12-08 | `d0d8b97` | Przenośna poprawka wejścia strzałek; CI `48065286772` zaliczone na MSVC, GCC i Clang |
| 2026-12-08 | `5fd1eec` | Zatwierdzony ośmioetapowy plan edytora webowego orkiestrowanego przez LLM i dwujęzyczna dokumentacja |
| 2026-12-08 | `d2f581e` | Polityka weryfikacji przede wszystkim lokalnej; pełne CI dla konkretnej potrzeby lub release |
| 2026-12-08 | `c5ffc11` | Etap 1 edytora webowego: fundament, bezpieczny JSON/revision, orkiestracja LLM, UI PL/EN, 6/6 testów, build produkcyjny i dwujęzyczny przewodnik |
| 2026-12-08 | `2bcfd61` | Etap 2 edytora webowego: wizualny Canvas, sześć pędzli, dokładne Undo/Redo, schematy kompaktowy/pięciowarstwowy, wieś LLM, 15/15 testów edytora i 7/7 testów zgodności C |

## Procedura aktualizacji

Przy każdym zadaniu:

1. Zapisz istotne ukończone prace i nierozwiązane kwestie.
2. Odnotowuj dowody testów oddzielnie od implementacji; nigdy nie uznawaj testów w kolejce lub niedostępnych za zaliczone.
3. Zapisuj nowe blokady i usuwaj je dopiero po weryfikacji.
4. Po publikacji dodaj skrót commita.
5. Na początku etapu ogłoś **„Etap X z 13 — nazwa”**.
6. Po zakończeniu etapu podsumuj wynik i zapytaj **„Czy zacząć Etap X z 13?”** przed rozpoczęciem kolejnego.
7. Zaktualizuj obie wersje językowe w tym samym commicie.
