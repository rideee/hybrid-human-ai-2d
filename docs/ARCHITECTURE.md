# Architektura

**English:** [ARCHITECTURE.en.md](ARCHITECTURE.en.md)

## Kierunek

Silnik jest podzielony na niezależny rdzeń symulacji, warstwę danych i zasobów oraz odłączalne narzędzia deweloperskie. Logika świata pozostaje wykonywalna bez okna, renderowania i urządzeń fizycznych.

## Cele builda

```text
engine_core (static C11) ─┬── engine_headless
                          ├── engine_pack (kompilator archiwów produkcyjnych)
                          ├── engine_game (Release, bez edytora)
                          ├── engine_raylib (opcjonalny adapter Raylib 5.5)
                          └── engine_editor_core ── engine_editor
                                                   (Raylib + Nuklear, DEVELOPER=1)
```

`engine_core` jest biblioteką statyczną. `engine_headless` stanowi podstawę automatycznej walidacji i zwraca niezerowy kod wyjścia przy błędzie. Cele graficzne nie mogą być wymagane do zbudowania testów rdzenia.

## Granice modułów

| Moduł | Odpowiedzialność | Nie może zależeć od |
|---|---|---|
| core | cykl życia silnika, pętla, areny | GUI i renderingu |
| diagnostics | logi, asercje, pomiary sekcji | edytora |
| ecs | encje, generacje, komponenty Sparse Set | Raylib |
| reflection | metadane typów i pól | Nuklear |
| input | akcje logiczne, bufory, replay | konkretnych systemów gry |
| animation | klipy, stany, zdarzenia klatek | renderera |
| assets | uchwyty, referencje, hot-reload DEV | edytora |
| tilemap | warstwy, chunki, autotiling | GUI |
| physics | broadphase, AABB, zbocza, raycast | renderera |
| save | dynamiczny stan, wersje, CRC32 | edytora |
| render/audio | deterministyczne kolejki, kamera i prezentacja PCM | logiki gry i Raylib |
| platform | wczytywanie tekstur/audio Raylib i obsługa urządzeń | wewnętrznych struktur symulacji |
| editor | GUI, Command Bus, Undo/Redo, EditorTool | builda Release |

## Pamięć

`EngineContext` posiada przez wartość areny Persistent, Level/Scene oraz podwójnie buforowane Frame/Scratch. Każda arena posiada jeden bufor przydzielany wyłącznie podczas inicjalizacji. Obiekty nie mogą żyć dłużej niż ich arena, zainicjalizowanych struktur aren nie wolno kopiować, a każdy stały tick przełącza i resetuje bufory scratch. Szczegółowe kontrakty własności i API znajdują się w `docs/API_REFERENCE.pl.md`.

## Determinizm

Stały krok symulacji, jawna kolejność systemów, bezpieczne generacje identyfikatorów i deterministyczny zapis danych stanowią wspólny kontrakt. Testy headless odtwarzają wejścia i porównują wynik po ustalonej liczbie ticków.

## Decyzje architektoniczne

Decyzje o trwałym wpływie na projekt są zapisywane w `docs/adr/`. Pierwsza decyzja ustala standard, cele builda i zależności bazowe.


## Konfiguracja i przepływ danych produkcyjnych

`ENGINE_DEVELOPER=ON` włącza hot-reload i dopuszcza edytor; `ENGINE_WITH_RAYLIB=ON` dodaje adaptery prezentacji i urządzeń; testy i walidację headless wybiera się niezależnie. Release ustawia opcje developer i Raylib na OFF. `engine_editor_core` jest osobną biblioteką statyczną, ale żaden obiekt edytora nie jest linkowany do `engine_game`.

Development czyta luźne JSON/zasoby. `engine_pack` waliduje manifest i zapisuje posortowane rekordy `HHA2PAK1` z CRC32 każdego wpisu. Release wczytuje archiwum do areny poziomu i używa tych samych typowanych uchwytów generacyjnych co development. Hot-reload nie może podmienić wpisów z archiwum luźnymi plikami. Gra posiada mapę, ECS, logikę triggerów, wejście, animacje, fizykę, zgłoszenia render/audio i dynamiczny zapis.

## Warstwy walidacji

Wykonywalne testy headless sprawdzają poszczególne kontrakty. Następnie fixtures CTest kompilują manifest demo i wykonują grę z archiwum. CI powtarza to na MSVC, GCC i Clang, buduje opcjonalny edytor/adapter w Debug oraz wykonuje Release bez edytora. Pomiary są obserwacjami opisanymi środowiskiem, nie wejściem symulacji ani asercjami determinizmu.
