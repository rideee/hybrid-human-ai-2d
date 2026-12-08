# Podręcznik silnika dla LLM

**English:** [LLM_ENGINE_MANUAL.md](LLM_ENGINE_MANUAL.md)

## Od czego zacząć

Przeczytaj `PROJECT_STATUS.pl.md`, `CEL_PROJEKTU.md`, `docs/ARCHITECTURE.md`, ten podręcznik oraz istotne nagłówki i testy. Angielski jest domyślnym językiem dokumentacji; każda zmiana dokumentacji musi równocześnie aktualizować wersję polską. Nie wnioskuj API z nazwy: sprawdź deklarację i implementację.

## Mapa systemu

- `engine_core`: statyczna biblioteka C11 z arenami, deterministyczną pętlą, diagnostyką, ECS/refleksją/JSON, zdarzeniami/wejściem/animacjami, tilemapami/fizyką/nawigacją, zasobami/archiwami/zapisem oraz kolejkami render/audio.
- `engine_editor_core`: stan edytora niezależny od GUI, Command Bus, edycja mapy, Inspector i narzędzia. Nigdy nie linkować do Release.
- `engine_raylib`: opcjonalny nieprzezroczysty adapter prezentacji/urządzeń. Żaden typ Raylib nie przenika do kontraktów rdzenia.
- `engine_editor`: opcjonalna aplikacja Nuklear/Raylib, tylko z `DEVELOPER=1`.
- `engine_headless` i `tools_cli/test_*`: walidacja wykonywalna.
- `engine_pack` i `engine_game`: pakowanie produkcyjne i wzorcowa gra bez edytora.
- `game/`: kompozycja i systemy konkretnej gry, a nie polityka rdzenia.

## Pamięć i czas życia

`Arena` posiada jedną alokację od `arena_init` do `arena_free`; zainicjalizowanych aren nie wolno kopiować. `arena_reset` unieważnia wszystkie wskaźniki. `ScratchArena` posiada dwa bufory; `scratch_swap` resetuje nowo aktywny. `EngineContext` posiada swoje areny przez wartość i zwalnia je w `engine_shutdown`.

Używaj pamięci trwałej dla rejestru/konfiguracji, poziomu dla map i encji sceny, a frame/scratch dla kolejek i ścieżek tymczasowych. Kod systemów i pętli klatki nie wywołuje `malloc`, `calloc`, `realloc` ani `free`. Pule o stałej pojemności zgłaszają przepełnienie zamiast rosnąć. CLI może przydzielić jawną arenę wejściową podczas inicjalizacji, nie na tick.

## Kolejność symulacji

Stosuj stały krok i jawną kolejność: wejście fizyczne → akcje logiczne → intencja gameplay → fizyka → systemy gameplay/animacja → stabilny odbiór FIFO zdarzeń → render/audio. Interpolacja i profilowanie nie zmieniają symulacji. Encje i uchwyty zasobów mają generacje; waliduj je po usunięciu/zwolnieniu. Nie iteruj według nieuporządkowanych wskaźników ani adresów.

`EventQueue` jest stabilnym FIFO. Odtwarzaj lub czyść kolejki klatki zgodnie z kontraktem; samo konsumowanie nie resetuje `count`. `WorldFlags` obsługuje indeksy 0–255. Nagranie wejścia przechowuje jeden `InputPhysicalState` na tick. Animacja emituje zdarzenia oznaczonych klatek tylko przy wejściu.

## Dodanie komponentu i systemu

1. Zdefiniuj zwykłą strukturę C i unikalny ID komponentu w `game/`.
2. Zarejestruj dokładny rozmiar/wyrównanie przez `ecs_register_component` przed dodaniem.
3. Dla edycji/serializacji zdefiniuj `FieldDescriptor[]` i `StructDescriptor`; użyj `offsetof`, właściwego rozmiaru, zakresów i nazw enum.
4. Dodawaj/usuwaj przez ECS i sprawdzaj każdy `EngineStatus`.
5. Zaimplementuj funkcję o jawnej kolejności, otrzymującą kontekst/magazyn. Dane chwilowe przydzielaj z areny.
6. Dodaj testy headless poprawnej pracy, błędnych uchwytów, granic pul i powtarzalności.

## JSON i pliki

`json_write_struct` zapisuje niesformatowane obiekty z rekurencyjnie alfabetycznymi kluczami. `json_read_struct` wymaga wszystkich zadeklarowanych pól, odrzuca nieznane i waliduje typy/zakresy. Własne formaty mają jawne wersje schematu i stabilną kolejność tablic. Zapis atomowy używa `.tmp`, a następnie podmienia cel.

Nie myl uproszczonego `tilemap_load_json` z pełnym pięciowarstwowym `editor_map_load_json`. Zasoby produkcyjne używają `HHA2PAK1`; `asset_acquire_packed` współdzieli wpisy rejestru, a hot-reload je pomija. Zapis zawiera tylko stan dynamiczny, nigdy statyczne definicje mapy.

## Zmiany edytora

Wszystkie edycje przechodzą przez Command Bus i zachowują pełny stan undo/redo. Wejście w PLAY wykonuje migawkę dynamicznych bajtów sceny; powrót do EDIT ją przywraca. Komponenty Inspectora wymagają zgodnych deskryptorów i wartości domyślnych. Workflow gry należy do `EditorTool`, bez zależności Nuklear/Raylib w logice headless. Zobacz `TOOL_CREATION_GUIDE.pl.md`.

## Checklist dostarczenia

1. Wykonaj jedną atomową zmianę i zaktualizuj testy.
2. Buduj C11 z ostrzeżeniami jako błędami na MSVC, GCC i Clang.
3. Uruchom wszystkie CTest i produkcyjne fixtures Release.
4. Sprawdź `git diff --check`; usuń generowane raporty, archiwa, zapisy i buildy ze zmian źródłowych.
5. Zaktualizuj dokumentację angielską/polską i oba pliki pamięci projektu.
6. Commituj i wysyłaj każdą publikowaną zmianę; oddziel implementację od potwierdzonego CI.
7. Ogłaszaj granice etapów i pytaj o wyraźną zgodę przed kolejnym.

## Polecenia

```sh
cmake -S . -B build -DENGINE_BUILD_HEADLESS=ON -DENGINE_BUILD_TESTS=ON -DENGINE_WITH_RAYLIB=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
cmake -S . -B build-release -DENGINE_DEVELOPER=OFF -DENGINE_WITH_RAYLIB=OFF -DENGINE_BUILD_TESTS=ON
cmake --build build-release --target engine_game engine_pack --config Release
ctest --test-dir build-release -C Release -R "production_(pack|vertical_slice)" --output-on-failure
```

Przy generatorze wielokonfiguracyjnym pliki mogą być w `Debug/` lub `Release/`. Bez lokalnego kompilatora użyj GitHub Actions i jawnie zgłoś ograniczenie zamiast deklarować lokalną weryfikację.
