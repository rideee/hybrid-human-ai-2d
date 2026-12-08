# Cel projektu: modularny silnik gier 2D w C z edytorem i workflow LLM-First

**English:** [PROJECT_GOAL.md](PROJECT_GOAL.md)

## 1. Cel nadrzędny

Zaprojektować, zaimplementować i udokumentować produkcyjny, modularny silnik gier 2D w standardzie C11/C17, który umożliwia tworzenie gier różnych gatunków bez zmiany rdzenia silnika. Silnik ma łączyć deterministyczną symulację, przewidywalne zarządzanie pamięcią, wydajny rendering i audio oraz wizualny edytor rozszerzalny o narzędzia tworzone na żądanie.

Projekt ma być od początku przystosowany do pracy **LLM-First + Human-in-the-Loop**: człowiek wyznacza cele i akceptuje rezultaty, a modele LLM mogą implementować małe, atomowe zadania, tworzyć mechaniki, mapy i narzędzia oraz samodzielnie weryfikować efekty przez kompilację i testy headless.

### Rezultat końcowy

Projekt zostanie uznany za zrealizowany, gdy repozytorium będzie zawierać:

- bibliotekę `engine_core` niezależną od okna, GUI i renderowania;
- aplikację `engine_editor` z edytorem map, inspektorem, historią Undo/Redo i rejestrem narzędzi;
- aplikację `engine_headless` do automatycznych testów i walidacji bez kontekstu graficznego;
- produkcyjny cel gry bez kodu edytora i hot-reloadu;
- kompletne moduły: pamięć, ECS, refleksja, JSON, zdarzenia, wejście, animacje, zasoby, tilemapy, fizyka, rendering, kamera, audio, Save/Load i diagnostyka;
- wzorcową grę demonstracyjną potwierdzającą współpracę wszystkich modułów;
- deterministyczne formaty danych oraz pipeline zasobów dla wersji deweloperskiej i produkcyjnej;
- zestaw testów automatycznych i regresyjnych;
- dokumentację wystarczającą nowemu modelowi LLM i użytkownikowi do pracy bez znajomości historii projektu.

## 2. Zasady architektoniczne

### 2.1. Język i kod

- Podstawowy standard implementacji: C11; projekt ma pozostać zgodny z C11/C17.
- Kompilatory docelowe: GCC, Clang i MSVC.
- Zakaz konstrukcji C++ i głębokich hierarchii obiektowych.
- Publiczne kontrakty znajdują się w `include/engine/*.h`; implementacje w `src/`.
- Pliki nagłówkowe nie zawierają ciał funkcji poza uzasadnionymi mikro-helperami matematycznymi.
- Nazewnictwo funkcji: `prefix_modulu_nazwa_akcji`, np. `ecs_create_entity()`.
- Stan jest przekazywany jawnie, przede wszystkim przez `EngineContext *ctx`; brak ukrytego stanu globalnego.
- Pełna obsługa błędów, bez pseudokodu, pustych implementacji i odroczonych `TODO` w dostarczanym etapie.
- Ostrzeżenia traktowane jako błędy: `-Wall -Wextra -Werror -pedantic` lub odpowiednik `/W4 /WX` dla MSVC.

### 2.2. Pamięć i determinizm

- Brak niekontrolowanych `malloc`, `calloc`, `realloc` i `free` w kodzie systemów oraz pętli klatki.
- `Persistent Engine Arena`: stan żyjący przez cały czas działania silnika.
- `Level/Scene Arena`: dane sceny zwalniane jako całość przy zmianie poziomu.
- `Frame/Scratch Arena`: dane tymczasowe resetowane co klatkę, z podwójnym buforowaniem tam, gdzie jest to potrzebne.
- Stałe pule obiektów tam, gdzie wymagana jest przewidywalna pojemność.
- Zakaz przechowywania wskaźników do pamięci klatkowej w obiektach długowiecznych.
- Symulacja korzysta ze stałego kroku czasu, domyślnie 60 Hz, niezależnego od liczby klatek renderowanych.
- Kolejność systemów, zdarzeń, iteracji i zapisu danych musi być jawna i stabilna.
- Determinizm jest sprawdzany przez powtarzalne wejścia i porównanie stanu po ustalonej liczbie ticków.

### 2.3. Dane i edytor

- Mapy i konfiguracje deweloperskie są przechowywane w JSON.
- Klucze JSON są sortowane alfabetycznie przed zapisem, aby diffy w Git były czytelne i powtarzalne.
- Każda struktura danych edytowalna lub serializowana ma deskryptory `FieldDescriptor`/`StructDescriptor`.
- Refleksja zasila Inspektor, serializację JSON i rejestrowanie zmian Undo/Redo.
- Edytor działa w trybie Immediate Mode GUI i jest całkowicie wyłączony z buildu produkcyjnego.
- Nowe narzędzia implementują wspólny interfejs `EditorTool` i rejestrują się w `EditorToolRegistry`.
- Wszystkie operacje edycyjne przechodzą przez wspólny Command Bus i są serializowalne do danych projektu.

## 3. Zamrożony stos technologiczny

| Obszar | Decyzja |
|---|---|
| Język | C11/C17, GCC / Clang / MSVC |
| Build | CMake >= 3.20 |
| Okno, grafika 2D, wejście urządzeń i audio | Raylib 5.5 |
| GUI edytora | Nuklear |
| JSON | cJSON z deterministycznym zapisem |
| Zależności | `third_party/raylib`, `third_party/nuklear`, `third_party/cjson` |
| Testy | Cele headless i testy uruchamiane przez CMake/CTest |
| Nowe biblioteki | Tylko po jawnej decyzji architekta |

Rdzeń `engine_core` nie może zależeć od Raylib ani Nuklear. Integracje platformowe należy umieszczać za jawnymi interfejsami, dzięki czemu logika pozostaje testowalna bez okna i urządzeń.

## 4. Docelowa struktura repozytorium

```text
game_engine_root/
├── CMakeLists.txt
├── include/engine/          # Publiczne kontrakty API
├── src/
│   ├── core/
│   ├── ecs/
│   ├── input/
│   ├── animation/
│   ├── assets/
│   ├── tilemap/
│   ├── physics/
│   ├── render/
│   ├── audio/
│   ├── save/
│   ├── diagnostics/
│   └── editor/
│       └── tools/
├── game/
│   ├── components/
│   └── systems/
├── assets/
├── maps/
├── schemas/
├── tests/
├── tools_cli/
├── third_party/
└── docs/
    ├── AGENTS.md
    ├── ARCHITECTURE.md
    ├── LLM_ENGINE_MANUAL.md
    ├── API_REFERENCE.md
    ├── DATA_FORMATS.md
    ├── TOOL_CREATION_GUIDE.md
    └── USER_LLM_WORKFLOW.md
```

## 5. Plan realizacji

Każdy etap kończy się działającym, kompilującym i sprawdzonym przyrostem. Nie wolno rozpoczynać kolejnego etapu z niespójnym API, błędami kompilacji lub czerwonymi testami. Dokumentację dotkniętych kontraktów aktualizuje się w tym samym zadaniu co kod.

### Etap 0 — Kontrakt projektu, szkielet i linia bazowa jakości

**Zakres**

- [ ] Utworzyć strukturę katalogów, `CMakeLists.txt` i konwencje repozytorium.
- [ ] Zdefiniować cele `engine_core`, `engine_headless` i docelowo `engine_editor` oraz build gry Release.
- [ ] Zintegrować zależności bez wprowadzania ich do rdzenia headless.
- [ ] Ustalić obsługę błędów, konwencje nazewnicze, własność pamięci i zasady wersjonowania API/danych.
- [ ] Przygotować minimalny test CLI oraz konfigurację CTest.
- [ ] Utworzyć `docs/AGENTS.md`, `docs/ARCHITECTURE.md` i rejestr decyzji architektonicznych.
- [ ] Ustalić sposób pomiaru wydajności i sceny referencyjne bez arbitralnego obiecywania wyników przed pomiarem.

**Kryteria odbioru**

- Czysta konfiguracja i kompilacja działa dla co najmniej jednego toolchainu, a skrypty nie blokują pozostałych.
- `engine_headless` uruchamia test i zwraca prawidłowy kod wyjścia.
- Zależności GUI nie są wymagane do zbudowania rdzenia i testów.
- Zasady pracy LLM i zakres architektury są zapisane w repozytorium.

### Etap 1 — Rdzeń, areny i deterministyczna pętla

**Zakres**

- [ ] Zaimplementować `arena_init`, `arena_alloc`, `arena_reset`, `arena_free` oraz kontrolę wyrównania i przepełnienia.
- [ ] Dodać areny Persistent, Level i Frame/Scratch z jawnym cyklem życia.
- [ ] Zdefiniować `EngineContext`, `engine_init`, `engine_tick` i `engine_shutdown`.
- [ ] Zaimplementować fixed timestep, akumulator, limit `frame_time` i interpolację renderowania.
- [ ] Zapewnić możliwość wykonania dokładnie N ticków w trybie headless.
- [ ] Dodać test 1000 iteracji klatek, resetów scratch i kontroli bilansu aren.

**Kryteria odbioru**

- Brak alokacji sterty systemowej w pętli symulacji.
- Testy wykrywają przekroczenie pojemności, błędne wyrównanie i użycie niezgodne z cyklem życia areny.
- Ta sama liczba ticków daje powtarzalny stan niezależnie od tempa wywołań pętli renderującej.

### Etap 2 — Diagnostyka, logi i profilowanie

**Zakres**

- [ ] Dodać `diagnostics.h/.c` z poziomami TRACE/INFO/WARN/ERROR.
- [ ] Zaimplementować pierścieniowy bufor logów z kontekstem ticka, encji, chunka i `file:line`.
- [ ] Dodać `diag_assert_msg` i spójne raportowanie błędów do CLI.
- [ ] Dodać pomiary sekcji: frame, input, physics, systems, render i editor_ui.
- [ ] Zapewnić czytelny raport końcowy i niezerowy kod wyjścia przy błędzie.

**Kryteria odbioru**

- Błąd testu wskazuje moduł, kontekst i przyczynę bez analizowania całego kodu.
- Profilowanie nie zmienia kolejności ani wyniku symulacji.
- Logi mają ograniczoną pamięć i nie powodują alokacji w pętli klatki.

### Etap 3 — ECS, refleksja i deterministyczny JSON

**Zakres**

- [ ] Zaimplementować Sparse Set ECS z tablicami sparse/dense i operacjami O(1).
- [ ] Zakodować encję jako `uint32_t`: 20 bitów indeksu i 12 bitów generacji.
- [ ] Dodać tworzenie, usuwanie, walidację generacji oraz rejestrację i iterację komponentów.
- [ ] Zaimplementować `FieldDescriptor` i `StructDescriptor` dla wymaganych typów pól.
- [ ] Zbudować serializację/deserializację cJSON z walidacją i sortowaniem kluczy.
- [ ] Dodać testy dangling entity, granic pul, usuwania z dense i JSON round-trip.

**Kryteria odbioru**

- Stary identyfikator usuniętej encji nie daje dostępu do nowej encji o tym samym indeksie.
- Dwukrotny zapis tych samych danych daje identyczny tekst JSON.
- Odczyt po zapisie odtwarza zgodne dane i wykrywa nieprawidłowe typy lub brak pól.

### Etap 4 — Zdarzenia, flagi świata, wejście i animacje

**Zakres**

- [x] Zaimplementować klatkową `EventQueue` alokowaną w Frame Arena.
- [x] Zdefiniować stabilną kolejność publikowania i konsumowania zdarzeń.
- [x] Dodać zdarzenia triggerów, śmierci, interakcji, przełączników i klatek animacji.
- [x] Dodać 256-bitowy wektor globalnych flag stanu.
- [x] Oddzielić wejścia fizyczne od akcji logicznych przez Action Map.
- [x] Dodać Input Buffer, Coyote Time i nagrywanie/odtwarzanie skryptów wejść.
- [x] Zaimplementować klipy sprite sheets, tryby LOOP/ONCE/PING_PONG, stany i przejścia animacji.
- [x] Emitować `EVENT_ON_ANIM_FRAME` dokładnie raz przy wejściu w oznaczoną klatkę.

**Kryteria odbioru**

- Ten sam skrypt wejść daje ten same zdarzenia i stan świata w headless.
- Klawiatura, gamepad i replay mogą sterować tą samą logiką bez zmian w systemach gry.
- Testy obejmują granice bufora wejścia, Coyote Time, zakończenie ONCE i ping-pong.

### Etap 5 — Tilemapy, chunki, kolizje i nawigacja

**Zakres**

- [x] Zaimplementować warstwy Ground, Props, Collision/Navigation, Triggers i Overhead.
- [x] Dodać chunki 32×32 jako bazę, z możliwością konfiguracji rozmiaru.
- [x] Ograniczyć przetwarzanie i rysowanie do widocznych oraz wymaganych chunków.
- [x] Zaimplementować autotiling dla 4 i 8 sąsiadów.
- [x] Zachować maski: solid, one-way, slope left/right, blocks sight i water/hazard.
- [x] Dodać Spatial Hash Grid, AABB z MTV, raycast oraz kolizje z tilemapą i zboczami 45°.
- [x] Zaimplementować A* i walidację osiągalności punktów kontrolnych.

**Kryteria odbioru**

- Testy obejmują narożniki, krawędzie chunków, platformy jednostronne, zbocza i granice mapy.
- Walidator map zwraca błąd dla uszkodzonego JSON i nieosiągalnego wyjścia.
- Wyniki pathfindingu i kolizji są powtarzalne dla tego samego scenariusza.

### Etap 6 — Zasoby, hot-reload i Save/Load

**Zakres**

- [x] Zaimplementować rejestr zasobów i `AssetHandle` z typem, indeksem i generacją.
- [x] Dodać współdzielenie zasobów, licznik referencji i zwalnianie przy zmianie sceny.
- [x] Dodać `asset_acquire`, `asset_release` i ochronę przed użyciem nieaktualnego uchwytu.
- [x] Zaimplementować hot-reload tekstur, audio, tilesetów i JSON w `DEVELOPER=1`.
- [x] Oddzielić statyczny opis mapy od dynamicznego stanu sesji.
- [x] Zaimplementować Save/Load z `schema_version`, walidacją pól i CRC32.
- [x] Dodać bezpieczny zapis tymczasowy i atomową podmianę pliku oraz obsługę uszkodzonego zapisu.
- [x] Zdefiniować migracje schematów i politykę zgodności wstecznej.

**Kryteria odbioru**

- Zasób współdzielony nie jest zwalniany, dopóki istnieją aktywne referencje.
- Hot-reload nie pozostawia wiszących uchwytów i nie wymaga restartu edytora.
- Uszkodzony lub nieobsługiwany zapis jest odrzucany z czytelnym komunikatem.
- Test Save → Load odtwarza dynamiczny stan bez nadpisywania definicji mapy.

### Etap 7 — Rendering, kamera i audio

**Zakres**

- [x] Zintegrować Raylib 5.5 wyłącznie w warstwie platformowej.
- [x] Zaimplementować batching sprite’ów i kafelków z sortowaniem po warstwie Z i teksturze.
- [x] Dodać interpolację pozycji między tickami.
- [x] Zaimplementować kamerę: smoothing, deadzone, clamp i screen-shake.
- [x] Dodać odtwarzanie SFX i muzyki, bufory PCM oraz mikser kanałowy.
- [x] Dodać podstawową kontrolę głośności, grup audio i zatrzymywanie dźwięków przy zmianie sceny.
- [x] Zintegrować Asset Registry z teksturami i audio.

**Kryteria odbioru**

- Rendering nie zmienia stanu symulacji.
- Kamera poprawnie ogranicza widok na krawędziach mapy i nie wpływa na współrzędne świata.
- Zmiana sceny zwalnia lub zachowuje zasoby zgodnie z licznikiem referencji.
- Pomiar potwierdza ograniczenie liczby wywołań rysowania dla sceny referencyjnej.

### Etap 8 — Fundament edytora i Command Bus

**Zakres**

- [x] Zintegrować Nuklear tylko w `engine_editor` z `DEVELOPER=1`.
- [x] Dodać widok sceny, wybór encji/kafelka i podstawowe panele.
- [x] Zaimplementować Command Bus oraz Undo/Redo dla wszystkich operacji edycyjnych.
- [x] Dodać tryby EDIT, PLAY/SIMULATE, PAUSE i Step Frame.
- [x] Zapewnić bezpieczny powrót z PLAY do stanu edycji.
- [x] Dodać przełączniki Grid, Hitboxes, AI Paths, Trigger Zones i Light Bounds.
- [x] Dodać zapis projektu jednym poleceniem do deterministycznego JSON.

**Kryteria odbioru**

- Build gry Release nie zawiera Nuklear ani kodu edytora.
- Sekwencja Do → Undo → Do → Redo przywraca właściwe stany.
- PLAY nie niszczy danych edytowanego poziomu.
- Zapis z edytora przechodzi walidację headless i daje czytelny diff.

### Etap 9 — Edytor map i dynamiczny Inspektor

**Zakres**

- [x] Dodać pędzle: pojedynczy, prostokątny, flood-fill, gumkę, pipetę i prefaby.
- [x] Dodać edycję warstw, triggerów, prefabów i właściwości kafelków.
- [x] Generować Inspektor z `FieldDescriptor` dla pól skalarnych, Vec2, Color i Enum.
- [x] Obsłużyć limity `min_val`/`max_val`, dodawanie komponentów i usuwanie encji.
- [x] Rejestrować zmiany pól jako komendy Undo/Redo.
- [x] Odświeżać autotiling i widoczne chunki po edycji bez pełnego przeładowania mapy.

**Kryteria odbioru**

- Nowy komponent z deskryptorami otrzymuje działający UI bez ręcznego pisania panelu.
- Każda operacja pędzla i Inspektora jest odwracalna oraz zapisywalna.
- Duża operacja flood-fill jest jedną komendą i nie uszkadza sąsiednich chunków.

### Etap 10 — On-Demand Tooling i wzorcowe narzędzie

**Zakres**

- [ ] Zaimplementować `EditorTool` z `on_init`, `on_gui`, `on_shutdown` i `user_data`.
- [ ] Dodać `EditorToolRegistry` i bezpieczny cykl życia narzędzi.
- [ ] Udostępnić narzędziom kontekst, Command Bus, refleksję, gizmos i tilemapę.
- [ ] Utworzyć `tool_trigger_switch.c` do łączenia dźwigni, płyt naciskowych, bram i flag.
- [ ] Zapewnić natychmiastowy zapis relacji do JSON i walidację bez restartu.
- [ ] Opisać wzorzec dodawania kolejnych narzędzi, np. dialogów, fal wrogów i krzywych patrolu.

**Kryteria odbioru**

- Przykładowe nowe narzędzie można dodać bez modyfikowania wewnętrznych modułów rdzenia.
- Rejestracja, zamknięcie i ponowna inicjalizacja nie powodują wycieków.
- Utworzone relacje działają w PLAY oraz po ponownym wczytaniu mapy.

### Etap 11 — Pipeline produkcyjny i wzorcowy vertical slice

**Zakres**

- [ ] Dodać kompilację JSON i luźnych zasobów do zversionowanych archiwów binarnych z CRC32.
- [ ] Oddzielić konfiguracje Dev i Release: kontrole pamięci, hot-reload, GUI i format zasobów.
- [ ] Zapewnić statyczny build produkcyjny bez edytora i hot-reloadu.
- [ ] Utworzyć niewielką grę demonstracyjną wykorzystującą mapę, ECS, wejście, animacje, fizykę, audio, triggery i Save/Load.
- [ ] Dodać scenariusz od edycji mapy, przez test headless, do uruchomienia buildu produkcyjnego.
- [ ] Zmierzyć pamięć, czas faz i liczbę draw calls na scenach referencyjnych.

**Kryteria odbioru**

- Demonstrator przechodzi pełny scenariusz bez ręcznych poprawek wygenerowanych danych.
- Release poprawnie odczytuje zasoby binarne i nie wymaga plików roboczych edytora.
- Headless potwierdza osiągalność mapy i deterministyczny wynik nagranego scenariusza.
- Wyniki wydajności są zapisane wraz ze środowiskiem pomiaru; ewentualne regresje mają test lub zgłoszenie.

### Etap 12 — Dokumentacja końcowa i stabilizacja

**Zakres**

- [ ] Uzupełnić `docs/LLM_ENGINE_MANUAL.md` o architekturę, pamięć, ECS, JSON i procedury rozwoju.
- [ ] Udokumentować każdy publiczny nagłówek i funkcję w `docs/API_REFERENCE.md`.
- [ ] Opisać wersje i schematy danych w `docs/DATA_FORMATS.md`.
- [ ] Opisać tworzenie `EditorTool`, GUI i Undo/Redo w `docs/TOOL_CREATION_GUIDE.md`.
- [ ] Przygotować `docs/USER_LLM_WORKFLOW.md` z promptami startowymi i checklistą odbioru.
- [ ] Zaktualizować `docs/AGENTS.md` i `docs/ARCHITECTURE.md` do stanu rzeczywistej implementacji.
- [ ] Przeprowadzić pełną regresję, testy czystego builda i przegląd zgodności dokumentacji z API.
- [ ] Sprawdzić pracę nowej sesji LLM wyłącznie na dokumentacji i wskazanych nagłówkach.

**Kryteria odbioru**

- Nowy model LLM może dodać komponent, system, test i narzędzie bez zgadywania kontraktów.
- Użytkownik potrafi zbudować projekt, uruchomić edytor i wykonać walidację według instrukcji.
- Nie ma nieudokumentowanych publicznych API ani rozjazdów między przykładami a formatami danych.
- Wszystkie testy przechodzą, a Release działa niezależnie od plików deweloperskich.

## 6. Standard Definition of Done dla każdego zadania

Zadanie jest ukończone dopiero, gdy:

1. Zmiana ma jeden jasno określony cel i nie zawiera niezwiązanych refaktoryzacji.
2. Publiczne API i własność pamięci są opisane w nagłówkach.
3. Kod jest kompletny, obsługuje błędy i nie zawiera pozostawionych luk implementacyjnych.
4. Zachowane są zasady C11, braku globalnego stanu i zerowych alokacji sterty w pętli klatki.
5. Dane edytowalne mają refleksję, walidację, deterministyczny JSON i obsługę Undo/Redo, jeśli ich dotyczą.
6. Dodano testy nowej funkcji oraz test regresyjny dla każdej naprawionej usterki.
7. `engine_headless` i pozostałe dotknięte testy przechodzą bez błędów.
8. Kompilacja przechodzi z włączonymi ostrzeżeniami jako błędami.
9. Dokumentacja i przykłady zostały zaktualizowane razem ze zmianą.
10. Rezultat został sprawdzony przez człowieka w zakresie zgodności z celem i jakości architektury.

## 7. Strategia testowania

### Testy jednostkowe

- areny: wyrównanie, reset, przepełnienie, cykl życia;
- ECS: generacje, sparse/dense, usuwanie i iteracja;
- refleksja i JSON: typy, granice, round-trip, stabilność tekstu;
- zdarzenia i flagi: kolejność, pojemność, brak duplikatów;
- wejście i animacje: bufory, stany, zdarzenia klatek;
- tilemapy i fizyka: chunki, maski, AABB, zbocza, raycast, A*;
- zasoby i Save/Load: referencje, generacje, CRC32, wersje i uszkodzone pliki.

### Testy integracyjne i regresyjne

- uruchomienie N ticków z nagranym wejściem i porównanie końcowego stanu;
- wczytanie mapy → symulacja → zapis → ponowne wczytanie;
- edycja w edytorze → Undo/Redo → JSON → walidacja headless;
- hot-reload zasobu podczas pracy edytora;
- budowa Dev i Release oraz potwierdzenie braku edytora w Release;
- każdy błąd: najpierw odtworzenie testem, potem poprawka, na końcu pełna regresja.

## 8. Workflow LLM-First + Human-in-the-Loop

1. Człowiek wybiera jeden etap lub jedną mechanikę i określa kryterium odbioru.
2. Model otrzymuje `docs/AGENTS.md`, `docs/LLM_ENGINE_MANUAL.md` oraz tylko istotne nagłówki i testy.
3. Model przedstawia krótki zakres zmian, a następnie dostarcza kompletne `.h`/`.c`, test i aktualizację dokumentacji.
4. Automatyczna weryfikacja obejmuje czysty build, testy headless i deterministyczne diffy danych.
5. Człowiek sprawdza zgodność z architekturą i wynik działania; nie zastępuje testów wyłącznie przeglądem kodu.
6. Błąd uruchamia pętlę **reprodukcja → test regresyjny → poprawka → pełna weryfikacja**.
7. Po etapie dokumentacja staje się kontraktem dla kolejnej, niezależnej sesji LLM.

## 9. Granice zakresu

- Silnik jest agnostyczny względem gatunku; mechaniki konkretnej gry należą do `game/`.
- Nie buduje się z góry wszystkich możliwych narzędzi — powstają jako `EditorTool` w odpowiedzi na realną potrzebę.
- Sieciowy multiplayer, zaawansowana fizyka brył sztywnych, pełny system oświetlenia i skryptowanie nie należą do podstawowego celu, chyba że zostaną osobno zaplanowane.
- Nowe zależności zewnętrzne i zmiany publicznych kontraktów wymagają jawnej decyzji architektonicznej.
- Hot-reload kodu logiki gry jest funkcją deweloperską oddzieloną od hot-reloadu zasobów; nie może komplikować ani osłabiać buildu Release.

## 10. Ostateczna definicja sukcesu

Silnik jest gotowy, gdy pozwala zespołowi człowiek–LLM przejść całą ścieżkę: **utworzyć dane i mechanikę → zobaczyć i zmienić je w edytorze → zapisać deterministycznie → sprawdzić automatycznie headless → uruchomić jako grę produkcyjną**. Ścieżka ta musi być powtarzalna, udokumentowana i odporna na utratę kontekstu między sesjami, bez rezygnacji z wydajności, jawnej własności pamięci i separacji rdzenia od narzędzi.
