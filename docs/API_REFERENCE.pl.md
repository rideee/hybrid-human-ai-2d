# Dokumentacja API

**English:** [API_REFERENCE.md](API_REFERENCE.md)

Aktualna wersja kontraktu: `0.12.0`, generacja ABI `0`.

## Własność pamięci

`Arena` posiada jeden bufor przydzielany wyłącznie przez `arena_init`. Zwalnia go `arena_free`. Nie wolno kopiować zainicjalizowanej `Arena` ani `ScratchArena`: kopie współdzieliłyby wskaźniki i mogłyby spowodować podwójne zwolnienie. `EngineContext` posiada trzy aren przez wartość i zwalnia je w `engine_shutdown`.

`arena_alloc` zwraca `NULL` dla zerowego rozmiaru, nieprawidłowego wyrównania, braku pojemności lub nieprawidłowej areny. Wyrównanie musi być niezerową potęgą dwójki. `arena_reset` unieważnia wcześniejsze alokacje bez zwalniania bufora.

`ScratchArena` posiada dwa bufory o tej samej pojemności. Alokacje pochodzą z aktywnego bufora. `scratch_swap` aktywuje i resetuje drugi bufor; nie wolno zachowywać wskaźników z poprzedniego bufora.

## API aren

```c
EngineStatus arena_init(Arena *arena, size_t capacity);
void arena_free(Arena *arena);
void *arena_alloc(Arena *arena, size_t size, size_t alignment);
void arena_reset(Arena *arena);
size_t arena_used(const Arena *arena);
size_t arena_remaining(const Arena *arena);
```

```c
EngineStatus scratch_init(ScratchArena *scratch, size_t capacity);
void scratch_free(ScratchArena *scratch);
Arena *scratch_current(ScratchArena *scratch);
void *scratch_alloc(ScratchArena *scratch, size_t size, size_t alignment);
void scratch_swap(ScratchArena *scratch);
```

## Konfiguracja silnika

`EngineConfig` wymaga niezerowych pojemności dla aren Persistent, Level i każdego bufora Scratch. Zerowe `fixed_delta` wybiera `1/60 s`. Ujemne wartości są odrzucane. `time_source` jest opcjonalne przy ręcznym sterowaniu symulacją i wymagane przez `engine_advance`. `on_tick` jest opcjonalne.

Callbacki zegara i ticka otrzymują jawne wskaźniki danych użytkownika. Nie jest używany globalny zegar ani globalny stan symulacji.

## API silnika

```c
EngineStatus engine_init(EngineContext *ctx, const EngineConfig *config);
EngineStatus engine_tick(EngineContext *ctx);
EngineStatus engine_advance(EngineContext *ctx, size_t *ticks_executed);
double engine_interpolation_alpha(const EngineContext *ctx);
void engine_request_stop(EngineContext *ctx);
int engine_is_running(const EngineContext *ctx);
void engine_shutdown(EngineContext *ctx);
```

- `engine_init` inicjalizuje wszystkie areny i uruchamia kontekst. Przy błędzie sprząta częściową inicjalizację.
- `engine_tick` przełącza bufory scratch, wywołuje `on_tick` i zwiększa `ctx->tick` dokładnie raz.
- `engine_advance` odczytuje wstrzyknięty zegar. Pierwsze wywołanie ustala punkt odniesienia. Czas klatki jest ograniczany do `0,25 s`; ujemny czas staje się zerem. Funkcja wykonuje zero lub więcej stałych ticków i zwraca ich liczbę.
- `engine_interpolation_alpha` zwraca `accumulator / fixed_delta` do interpolacji renderowania.
- `engine_request_stop` blokuje kolejne ticki. Tick zatrzymanego kontekstu zwraca `ENGINE_STATUS_INVALID_STATE`.
- `engine_shutdown` zwalnia wszystkie areny i zeruje cały kontekst.

## Wartości stanu

| Wartość | Znaczenie |
|---|---|
| `ENGINE_STATUS_OK` | Operacja zakończona sukcesem |
| `ENGINE_STATUS_INVALID_ARGUMENT` | Nieprawidłowy, zerowy lub uszkodzony argument |
| `ENGINE_STATUS_FAILURE` | Ogólny błąd zarezerwowany dla przyszłych podsystemów |
| `ENGINE_STATUS_OUT_OF_MEMORY` | Nie udało się przydzielić początkowej areny |
| `ENGINE_STATUS_INVALID_STATE` | Operacja jest niedozwolona w bieżącym stanie kontekstu |

## Walidacja headless

```sh
./build/engine_headless --self-test
./build/engine_memory_headless
```

Wykonywalny test pamięci sprawdza wyrównanie, odrzucanie przepełnienia, reset, przełączanie scratch, 1000 ticków z alokacjami, limit zegara `0,25 s` i deterministyczne odtworzenie dwóch symulacji po 600 ticków.

## Diagnostyka

`Diagnostics` jest osadzone w `EngineContext` i korzysta z tego samego wstrzykniętego zegara. Bufor pierścieniowy przechowuje 64 wpisy ze stałymi, 256-bajtowymi komunikatami. Logowanie, asercje i profilowanie nie przydzielają pamięci na stercie.

Każdy wpis zawiera numer sekwencji, poziom, tick, ID encji, współrzędne chunka, plik źródłowy, linię i sformatowany komunikat. `diag_log_get` odczytuje wpisy chronologicznie. Pełny bufor nadpisuje najstarszy wpis i zwiększa `dropped_messages`.

```c
DIAG_LOG(&ctx->diagnostics, DIAG_LEVEL_INFO, "loaded %u tiles", count);
DIAG_LOG_CONTEXT(&ctx->diagnostics, DIAG_LEVEL_WARN, &source, "entity issue");
DIAG_ASSERT(&ctx->diagnostics, condition, "invalid entity %u", entity_id);
```

Poziomy to `TRACE`, `INFO`, `WARN` i `ERROR`. `diag_set_minimum_level` filtruje komunikaty bez zużywania numerów sekwencji. Niepowodzenie `DIAG_ASSERT` zapisuje błąd i zwraca zero; spełniona asercja zwraca jeden.

Sekcje profilowania to `frame`, `input`, `physics`, `systems`, `render` i `editor_ui`. `diag_scope_begin` zwraca `DiagScope`, a `diag_scope_end` zapisuje liczbę wywołań oraz czas ostatni, całkowity i maksymalny. Ujemny czas jest ograniczany do zera. Każdy tick silnika mierzy `frame` i `systems`, jeśli dostępny jest zegar.

```c
DiagScope scope = diag_scope_begin(&ctx->diagnostics, DIAG_SECTION_PHYSICS);
physics_update(&ctx);
diag_scope_end(&scope);
```

`diag_clear_logs` resetuje wyłącznie bufor logów. `diag_reset_profiling` resetuje wyłącznie statystyki sekcji. Stan diagnostyki nie jest częścią deterministycznego wyniku rozgrywki.

Uruchom `./build/engine_diagnostics_headless`, aby sprawdzić bufor, filtrowanie, kontekst, asercje, pomiary i integrację z silnikiem.

## Sparse Set ECS

`Entity` jest typu `uint32_t`: bity 0–19 zawierają indeks, a bity 20–31 niezerową generację. `ecs_init` rezerwuje encje, listę wolnych indeksów i metadane pul z aren przekazanej przez wywołującego. `ecs_register_component` rezerwuje indeksy sparse, identyfikatory dense i bajty komponentów z tej samej areny. Żadna operacja ECS nie alokuje na stercie.

```c
Ecs ecs;
Entity player;
Transform transform = {0};
ecs_init(&ecs, &ctx.level_arena, 1024, 16);
ecs_register_component(&ecs, COMPONENT_TRANSFORM, sizeof(Transform), _Alignof(Transform));
player = ecs_create_entity(&ecs);
ecs_add_component(&ecs, player, COMPONENT_TRANSFORM, &transform);
```

- `ecs_create_entity` zwraca `ECS_INVALID_ENTITY` po wyczerpaniu pojemności.
- `ecs_destroy_entity` usuwa wszystkie komponenty, zwiększa generację i recyklinguje indeks.
- `ecs_entity_alive` odrzuca nieaktualne generacje.
- `ecs_add_component` odrzuca duplikaty; `ecs_get_component` zapewnia dostęp O(1).
- `ecs_remove_component` stosuje swap-remove i aktualizuje indeks sparse przeniesionej encji.
- `ecs_component_count` zwraca liczbę elementów dense w zarejestrowanej puli.

Pamięć zainicjalizowanego `Ecs` należy do jego areny. Reset lub zwolnienie areny unieważnia cały ECS; nie wolno go kopiować ani zachowywać wskaźników komponentów po zmianach strukturalnych.

## Refleksja i deterministyczny JSON

`FieldDescriptor` opisuje nazwę pola, typ, przesunięcie, rozmiar, zakres i opcjonalne metadane enum. Obsługiwane typy to `INT`, `FLOAT`, `BOOL`, `STRING`, `VEC2`, `COLOR` i `ENUM`. `StructDescriptor` grupuje pola struktury C.

`json_write_struct` zapisuje JSON bez białych znaków z alfabetycznie posortowanymi kluczami, również w obiektach wektora i koloru. Ponowny zapis tych samych danych daje identyczny tekst. `json_read_struct` wymaga wszystkich zadeklarowanych pól i odrzuca pola nieznane lub zduplikowane, błędne wartości i typy, liczby poza zakresem oraz za długie stringi.

```c
EngineStatus status = json_write_struct(&CHARACTER_DESCRIPTOR, &stats, buffer, sizeof(buffer));
status = json_read_struct(&CHARACTER_DESCRIPTOR, buffer, strlen(buffer), &restored);
```

`ENGINE_STATUS_VALIDATION_ERROR` oznacza nieprawidłowy JSON lub niezgodność ze schematem. `ENGINE_STATUS_BUFFER_TOO_SMALL` oznacza zbyt mały bufor wyjściowy. cJSON 1.7.19 jest dołączony na licencji MIT. Jego alokacje są ograniczone do parsowania i zapisu JSON poza tickiem symulacji; trwały bufor wyjściowy dostarcza wywołujący.

Uruchom `./build/engine_ecs_json_headless`, aby sprawdzić generacje, sparse/dense, round-trip, determinizm i walidację.


## Zdarzenia i flagi świata

`EventQueue` jest inicjalizowana z bieżącej areny Frame/Scratch i ma stałą pojemność. Publikowanie dopisuje zdarzenie z monotonicznie rosnącym numerem sekwencji. `event_peek` i `event_consume` zachowują kolejność FIFO; konsumpcja przesuwa kursor i nigdy nie zwraca tego samego zdarzenia ponownie. `event_queue_clear` resetuje kolejkę dla nowej klatki. Wbudowane typy obejmują triggery, śmierć, interakcje, przełączniki i oznaczone klatki animacji; wartości od `ENGINE_EVENT_USER` są przeznaczone dla gry.

`WorldFlags` zawiera dokładnie 256 bitów. `world_flags_set`, `world_flags_toggle` i `world_flags_get` korzystają ze stabilnych indeksów od 0 do 255. Mutacja poza zakresem zwraca `ENGINE_STATUS_INVALID_ARGUMENT`.

## Wejście, buforowanie i replay

`InputActionMap` przypisuje maksymalnie cztery kontrolki klawiatury lub gamepada do każdej z 64 akcji logicznych. Gameplay odczytuje akcje zamiast fizycznych kontrolek. `input_update` wywołuje się dokładnie raz na stały tick; funkcja wyznacza stan down, pressed, released i bufora. Naciśnięcie zapełnia skonfigurowany bufor wejścia; starsze wartości są starzone przed dodaniem nowych naciśnięć. `input_consume_buffer` blokuje ponowne użycie po zaakceptowaniu akcji przez grę.

Coyote Time również działa na tickach. Wywołanie `input_update_coyote` z niezerową wartością grounded odnawia skonfigurowany przedział. Po opuszczeniu ziemi `input_update` starzeje licznik, a `input_can_use_coyote` zwraca pozostałe ticki.

`InputScript` przechowuje pełne stany `InputPhysicalState` dla kolejnych klatek w arenie dostarczonej przez wywołującego. Nagrywanie i sekwencyjne odtwarzanie korzystają z tej samej logiki `input_update`, dzięki czemu klawiatura, gamepad i replay sterują tymi samymi systemami gry. Odtworzenie poza końcem nagrania zwraca `ENGINE_STATUS_INVALID_STATE`.

## Animacje

`AnimationClip` wskazuje klatki sprite sheet z niezerowym czasem trwania mierzonym w tickach. Tryby to `ANIMATION_LOOP`, `ANIMATION_ONCE` i `ANIMATION_PING_PONG`. `AnimationController` wybiera nazwane stany przez `animation_request_state`; żądanie aktywnego stanu niczego nie zmienia, a zmiana stanu restartuje nowy klip.

`animation_update` przesuwa animację o jeden tick i publikuje `ENGINE_EVENT_ON_ANIM_FRAME` dokładnie raz przy wejściu w oznaczoną klatkę. ONCE zatrzymuje się na ostatniej klatce i ustawia `finished`; LOOP zawija odtwarzanie; PING_PONG odwraca kierunek na końcach bez duplikowania skrajnej klatki. Przy oznaczonych klatkach wywołujący musi dostarczyć poprawną kolejkę zdarzeń.

Uruchom `./build/engine_gameplay_headless`, aby sprawdzić FIFO i pojemność, wszystkie pozycje 256 flag, granice bufora i Coyote Time, determinizm replay klawiatury/gamepada, przejścia stanów, LOOP, zakończenie ONCE, kolejność PING_PONG i unikalność zdarzeń animacji.


## Tilemapy, chunki i autotiling

`Tilemap` przechowuje warstwy Ground, Props, Collision/Navigation, Triggers i Overhead w tablicach wierszowych należących do areny. Bazowy chunk ma 32×32; `tilemap_init` przyjmuje inny rozmiar od 1 do 256. Dostęp poza mapą zwraca `NULL`. `tilemap_set` oznacza jako brudne chunk zawierający kafel i jego sąsiadów, aby krawędzie autotilingu były poprawne.

`tilemap_process_visible_chunks` przetwarza tylko brudne chunki przecinające wymagany prostokąt kafli i zwraca ich liczbę. Ground i Props otrzymują maskę czterech sąsiadów w bitach 0–3 (północ/wschód/południe/zachód) oraz przekątne w bitach 4–7 dla autotilingu ośmiu sąsiadów.

Flagi kafli to `SOLID`, `ONE_WAY`, `SLOPE_LEFT`, `SLOPE_RIGHT`, `BLOCKS_SIGHT`, `WATER` i `HAZARD`. `tilemap_load_json` waliduje szerokość, wysokość, rozmiar chunka, dokładnie `width*height` liczbowych kafli kolizji, start i wyjście. ID 0–7 oznaczają pusty, solid, one-way, slope lewy/prawy, blokadę widzenia, wodę i hazard. Funkcja odrzuca błędne dane i nieosiągalne wyjście.

## Spatial hash i kolizje

`SpatialHash` korzysta z pól i węzłów o stałej pojemności w arenie. Wstawienie dodaje AABB encji do każdej przeciętej komórki jednostkowej. Zapytania zwracają unikalne encje w kolejności wstawiania i nie przekraczają pojemności wywołującego. Po ruchu należy wyczyścić siatkę i ponownie wstawić encje.

`aabb_mtv` zwraca normalną i głębokość minimalnego przesunięcia dla przecinających się prostokątów. `physics_move_aabb` rozwiązuje najpierw oś X, potem Y względem kafli Collision/Navigation. Kafle one-way kolidują tylko podczas ruchu w dół znad platformy. Slope prawy wznosi się w prawo, lewy w lewo; powierzchnia chodzenia ma 45 stopni. Wynik zgłasza kontakt osi, uziemienie, one-way i slope.

`physics_raycast` wykonuje deterministyczne przechodzenie siatki od origin wzdłuż direction dla wybranej maski kafli. Kierunek jest normalizowany wewnętrznie. Trafienie zawiera współrzędne kafla, pozycję, normalną powierzchni i dystans.

## Nawigacja

`navigation_find_path` stosuje czterokierunkowe A* na niesolidnych kafelach Collision/Navigation. Kolejność sąsiadów to góra, lewo, prawo, dół; przy równym wyniku wybierany jest niższy liniowy indeks kafla. Ścieżka zawiera start i cel oraz korzysta ze scratch wywołującego. `navigation_validate_checkpoints` sprawdza każdy kolejny odcinek i zwija arenę scratch między odcinkami. Brak ścieżki zwraca `ENGINE_STATUS_VALIDATION_ERROR`.

Uruchom `./build/engine_tilemap_physics_headless`, aby sprawdzić narożniki, granice chunków, autotiling, MTV, deduplikację spatial, platformy one-way, slopes, raycast, granice mapy, deterministyczne A*, osiągalność checkpointów, błędny JSON i nieosiągalne wyjście.


## Rejestr zasobów i hot-reload

`AssetRegistry` przechowuje wpisy o stałej pojemności w arenie wywołującego. `AssetHandle` zawiera 8-bitowy typ, 12-bitowy indeks i 12-bitową generację. Obsługiwane typy to tekstura, audio, tileset i JSON. `asset_acquire` współdzieli aktywny wpis ścieżki/typu i zwiększa licznik referencji. `asset_release` unieważnia wpis dopiero po zwolnieniu ostatniej referencji; `asset_release_scene` zwalnia wszystkie aktywne wpisy.

Generacje zwolnionych wpisów są zachowywane przy ponownym użyciu slotu, dlatego stary uchwyt nie może ponownie stać się ważny. `asset_data` zwraca bieżące bajty i rozmiar tylko dla aktywnego uchwytu. Zasoby zajmują pamięć areny do jej resetu; reload przydziela nową pamięć i nie udostępnia wiszącego wskaźnika przez uchwyt.

Przy `ENGINE_DEVELOPER=ON` (`DEVELOPER=1`) `asset_hot_reload` ponownie wczytuje zmienione aktywne pliki. Niezerowe `force_all` pomija kontrolę znaczników czasu. Uchwyty i referencje pozostają stabilne podczas reloadu. Build produkcyjny zwraca `ENGINE_STATUS_INVALID_STATE` i nie wykonuje hot-reload.

## Save/Load, CRC32 i migracje

Plik zapisu zawiera wyłącznie dynamiczny stan przekazany przez wywołującego, nigdy statyczną definicję mapy. Stały nagłówek binarny zawiera magic, rozmiar nagłówka, `schema_version`, rozmiar payloadu i CRC32. `save_write_file` zapisuje `path.tmp`, opróżnia i zamyka plik, a następnie atomowo podmienia cel operacją właściwą dla platformy. Błąd przed podmianą zachowuje istniejący zapis.

`save_read_file` waliduje magic, rozmiary, niezerową wersję i CRC przed zwróceniem payloadu w arenie. Uszkodzenie, obcięcie, nieobsługiwana nowsza wersja i brak migracji zwracają `ENGINE_STATUS_VALIDATION_ERROR`. Każda migracja konwertuje dokładnie jedną wersję do następnej przez `SaveMigrationStep`; zgodność wsteczna wymaga jawnego, przetestowanego kroku dla każdej obsługiwanej starej wersji. Nowe zapisy powinny używać bieżącej wersji schematu gry.

Uruchom `./build/engine_assets_save_headless`, aby sprawdzić współdzielenie, stare uchwyty, zwolnienie sceny, wymuszony hot-reload, round-trip dynamicznego stanu bez zmiany mapy, uszkodzone CRC, nieobsługiwane wersje i migrację v1 do v2.


## Rendering i interpolacja

`RenderQueue` korzysta z pamięci Frame Arena przekazanej przez wywołującego. `render_queue_push` nadaje monotonicznie rosnący numer sekwencji, a `render_queue_finish` wykonuje stabilne sortowanie przez wstawianie według Z, uchwytu tekstury, a następnie sekwencji. Sortowanie grupuje sąsiadujące sprite’y w batche tekstury/Z bez niedeterministycznej zmiany kolejności treści w tej samej warstwie. `RenderSprite.source` wybiera region atlasu/kafla; zerowa szerokość i wysokość oznaczają pełną teksturę.

`render_interpolate` ogranicza alpha do zakresu 0–1 i zwraca wartość interpolowaną bez modyfikowania pozycji symulacji. `render_measure` odrzuca sprite’y poza widokiem AABB i raportuje liczbę widocznych, odrzuconych oraz grupy draw-call. Opcjonalne tablice offsetów i liczników opisują widoczne zakresy batchy. Rendering nie zapisuje stanu ECS, fizyki ani logiki gry.

## Kamera

`Camera2D` obsługuje wykładnicze wygładzanie, deadzone celu, ograniczanie mapy zależne od zoomu, deterministyczny screen-shake xorshift i współczynniki parallaksy. Mapy mniejsze niż viewport są centrowane. `camera_render_position` dodaje shake wyłącznie do pozycji prezentacji; współrzędne symulacji pozostają niezmienione. `camera_screen_to_world` uwzględnia środek viewportu, zoom i shake.

## Audio PCM

`AudioMixer` posiada tablicę głosów o stałej pojemności w arenie wywołującego. Głosy odwołują się do aktywnych uchwytów `ASSET_TYPE_AUDIO` i przeplatanych próbek signed 16-bit PCM należących do wywołującego. PCM musi pozostać ważny podczas odtwarzania. `audio_mix` obsługuje wejście i wyjście mono/stereo, powiela mono do stereo, uśrednia stereo do mono, stosuje głośność master/grupy, zapętla lub kończy głosy oraz saturuje sumę do `int16_t`. Unieważnione zasoby wyciszają i zatrzymują swoje głosy.

Grupy to `MUSIC`, `SFX` i `UI`. Głośność jest ograniczana do 0–1. `audio_stop_group` zatrzymuje jedną grupę; podczas zmiany sceny należy wywołać `audio_stop_scene` przed `asset_release_scene`. Miksowanie nie modyfikuje stanu logiki gry.

## Opcjonalna platforma Raylib 5.5

Konfiguracja z `-DENGINE_WITH_RAYLIB=ON` buduje `engine_raylib`. Domyślny build i wszystkie testy headless nie wymagają urządzenia graficznego ani audio. `RaylibPlatform` jest nieprzezroczysty i nie ujawnia żadnego typu Raylib w publicznym API. Przydziel go w pamięci trwałej z użyciem `raylib_platform_size`, zainicjalizuj areną i aktywnym `AssetRegistry`, a przed zwolnieniem pamięci zamknij przez `raylib_platform_shutdown`.

Adapter wczytuje tekstury, dźwięki i muzykę z bieżących bajtów rejestru, używając rozszerzenia ścieżki zasobu. `raylib_platform_draw` przekazuje zakończoną kolejkę w trybie kamery 2D Raylib, stosując ten sam culling i grupowanie Z/tekstura co `render_measure`. SFX/UI używają `Sound`, a muzyka strumieniowanego `Music`. Zastosuj głośności miksera przez `raylib_platform_set_volumes`, obsługuj strumienie przez `raylib_platform_update_audio`, a przed zwolnieniem zasobów sceny zatrzymaj odtwarzanie przez `raylib_platform_stop_scene`. Po hot-reload zasobu wywołaj `raylib_platform_unload` i odpowiednią funkcję wczytującą, aby odświeżyć dane GPU/audio. Raylib 5.5 jest dołączony na licencji zlib.

Uruchom `./build/engine_render_audio_headless`, aby sprawdzić kolejność, batching atlasów, culling, interpolację, granice kamery, deadzone, deterministyczny shake, parallaksę, konwersję współrzędnych, kanały PCM, grupy, głośność, pętle, saturację, zatrzymanie sceny i stare uchwyty. CI kompiluje także opcjonalny adapter na MSVC, GCC i Clang.


## Fundament edytora i Command Bus

`engine_editor_core` zawiera logikę edytora niezależną od GUI i nie jest linkowany do `engine_core` ani `engine_game`. `EditorCommand` dostarcza trwałe callbacki `execute`/`undo` i dane użytkownika. `EditorCommandBus` przechowuje historię o stałej pojemności w arenie wywołującego. Wykonanie komendy po Undo odcina gałąź redo; nieudana akcja nie przesuwa historii, a pełna historia odrzuca komendę przed wykonaniem.

`editor_edit_tile` jest ścieżką edycji mapy: zachowuje poprzedni kafel, wykonuje zmianę przez bus i obsługuje Undo/Redo bez drugiej ścieżki mutacji w edytorze. Zmiana selekcji i overlayów jest stanem widoku, a nie komendą edycji świata.

`EditorState` rozpoczyna w EDIT. `editor_enter_play` zapisuje migawkę bajtów dynamicznej sceny wywołującego. PLAY wykonuje kroki przez `editor_advance`; PAUSE pozwala na dokładnie jeden callback przez `editor_step_frame`; `editor_resume` wznawia PLAY. `editor_return_to_edit` przywraca migawkę, pozostawiając edytowaną mapę i historię komend. Funkcje edycji świata i historii odrzucają wywołania poza EDIT.

`EditorSelection` identyfikuje encję albo kafel/warstwę. Bity overlayów obejmują Grid, Hitboxes, AI Paths, Trigger Zones i Light Bounds. `editor_project_write_json` serializuje wersję schematu, selekcję i overlaye przez `EDITOR_PROJECT_DESCRIPTOR`; `editor_save_project` atomowo zapisuje deterministyczny JSON z posortowanymi kluczami.

## Edytor Nuklear i Release gry

Przy `ENGINE_WITH_RAYLIB=ON`, `ENGINE_BUILD_EDITOR=ON` i `ENGINE_DEVELOPER=ON` CMake buduje `engine_editor`. Nuklear występuje wyłącznie w jego celu wsparcia i pliku wykonywalnym. Edytor udostępnia scenę kafli, wybór encji/kafli, Inspector, kontrolę trybów, Step Frame, Undo/Redo, pędzle kafli, przełączniki overlayów i zapis projektu jedną komendą. `EditorNuklear` jest nieprzezroczysty; konwersja wierzchołków oraz backend wejścia/renderowania Raylib pozostają poza rdzeniem.

`engine_game` linkuje wyłącznie `engine_core`. CI konfiguruje i buduje ten cel z `ENGINE_DEVELOPER=OFF`, `ENGINE_WITH_RAYLIB=OFF` i wyłączonymi testami, sprawdzając, że Release gry nie wymaga edytora ani Nuklear.

Uruchom `./build/engine_editor_headless`, aby sprawdzić rozgałęzienia komend, Do/Undo/Redo kafli, przywracanie migawki PLAY, PAUSE i Step, selekcję, wszystkie overlaye, walidację/determinizm JSON i atomowy zapis.


## Edytor map i dynamiczny Inspektor

`editor_apply_brush` wykonuje pojedynczy kafel, prostokąt, czterokierunkowy flood-fill, gumkę lub prefab jako jedną komendę. Argumenty `start` i `end` muszą wskazywać kafle mapy; dla prostokąta kolejność narożników jest dowolna. Gumka zeruje kompletny `Tile`. `EditorPrefab` zawiera po jednym kaflu dla wszystkich pięciu warstw i jest stemplowany od `start`. Opcjonalne `changed_tiles` zwraca liczbę rzeczywiście zmienionych kafli. Niezmieniająca operacja nie zużywa wpisu historii. `editor_pick_tile` realizuje pipetę i nie modyfikuje mapy ani historii.

Każda komenda pędzla przechowuje poprzednie i następne kafle w arenie historii. Flood-fill przydziela przechodnią kolejkę i mapę odwiedzin w tej samej arenie, dlatego wymaga pamięci proporcjonalnej do rozmiaru mapy. Do/Undo/Redo oznacza tylko zmienione chunki i ich sąsiadów jako brudne, a następnie przelicza autotiling w prostokącie operacji powiększonym o jeden kafel. `editor_edit_tile` stosuje to samo odświeżanie.

```c
uint32_t changed;
TilePoint from = {4, 4};
TilePoint to = {12, 9};
editor_apply_brush(&editor, &map, EDITOR_BRUSH_RECTANGLE,
                   TILE_LAYER_GROUND, from, to, &tile, NULL, &changed);
```

`editor_map_write_json` zapisuje `schema_version`, wymiary, rozmiar chunka i wszystkie warstwy w stabilnej kolejności. Klucze obiektów są alfabetyczne; każdy kafel zawiera `id` i `mask`, a autotiling jest odtwarzany przy wczytaniu. `editor_map_load_json` ściśle sprawdza wersję, nazwy i rozmiary warstw oraz zakresy pól, inicjuje mapę w arenie wywołującego i przelicza autotiling. `editor_save_map` zapisuje przez `path.tmp` i atomowo podmienia plik. Format mapy edytora jest odrębny od starszego, uproszczonego wejścia `tilemap_load_json`.

`EditorInspector` wiąże zarejestrowane komponenty ECS z `StructDescriptor` i niezmiennymi wartościami domyślnymi. Deskryptor musi mieć rozmiar zgodny z pulą ECS, a jego pola muszą mieścić się w strukturze. `editor_inspector_register` nie wymaga ręcznego GUI dla kolejnego komponentu. `editor_inspector_edit_field` obsługuje `INT`, `FLOAT`, `BOOL`, `STRING`, `VEC2`, `COLOR` i `ENUM`; sprawdza rozmiary typów, `min_val`/`max_val`, długość stringów i zakres nazw enum. Każda zmiana kopiuje poprzedni i następny kompletny komponent do jednej komendy Undo/Redo.

`editor_inspector_add_component` używa wartości domyślnych, a `editor_inspector_remove_component` zachowuje poprzednie bajty. `editor_inspector_delete_entity` usuwa encję wraz z komponentami; Undo przywraca ten sam identyfikator i generację, wszystkie komponenty, kolejność dense/sparse, metadane wolnych indeksów oraz selekcję. Jak w całym Command Bus operacje należy cofać w odwrotnej kolejności historii.

Edytor Nuklear udostępnia wybór warstwy, wszystkie pędzle, dwustopniowy prostokąt, właściwości `id`/`mask`, generowany Inspector oraz dodawanie, usuwanie i kasowanie komponentów/encji. Przycisk `Save all` zapisuje zarówno projekt edytora, jak i pełną mapę. Uruchom `./build/engine_editor_map_headless`, aby sprawdzić flood-fill między chunkami, wszystkie typy pól, ograniczenia, prefaby, deterministyczny round-trip mapy i dokładne przywracanie ECS.


## On-Demand Tooling i trigger_switch

`EditorTool` definiuje nazwę, `on_init`, `on_gui`, `on_shutdown` i jawne `user_data`. Wszystkie callbacki są wymagane. `EditorToolContext` przekazuje kontekst silnika, `EditorState` z Command Bus, ECS, refleksję Inspectora, gizmos i tilemapę bez ujawniania Nuklear. `EditorGizmos` zawiera callbacki linii i prostokąta z własnym `user_data`.

`editor_tool_registry_init` rezerwuje stałą liczbę narzędzi w arenie. `editor_tool_register` odrzuca brak callbacków, puste i zduplikowane nazwy oraz przepełnienie; dopiero udany `on_init` dodaje narzędzie. `editor_tool_run_gui` wywołuje narzędzia w kolejności rejestracji. `editor_tool_registry_shutdown` wywołuje `on_shutdown` w odwrotnej kolejności, jest idempotentne i pozwala ponownie zainicjować rejestr. Rejestr nie jest właścicielem zewnętrznego `user_data`; narzędzie sprząta zasoby w swoich callbackach.

`TriggerSwitchGraph` przechowuje relacje o stałej pojemności i stabilnych ID. `TriggerSwitchRelation` łączy źródło typu lever/pressure plate, encję bramy, flagę świata 0–255 i opcjonalną inwersję. `trigger_switch_add` oraz `trigger_switch_remove` działają tylko w EDIT, przechodzą przez Command Bus i przywracają kolejność tablicy przy Undo. `trigger_switch_validate` sprawdza typy, flagi, unikalne ID oraz opcjonalnie żywotność encji ECS.

`trigger_switch_write_json` i `trigger_switch_save` zapisują relacje oraz `schema_version` z alfabetycznymi kluczami; zapis pliku jest atomowy. `trigger_switch_load_json` waliduje dane, odtwarza `next_id` i może sprawdzić encje bez restartu edytora. `trigger_switch_update` obsługuje początkowo oczekujące zdarzenia: lever przełącza flagę przy INTERACTION/SWITCH, pressure plate ustawia ją według wartości TRIGGER, a inwersja odwraca wynik. Dla każdej aktywacji publikowany jest nowy `ENGINE_EVENT_SWITCH` skierowany do bramy. Zdarzenia wygenerowane podczas przebiegu są pozostawione do kolejnego wywołania, co zapobiega pętli w tej samej fazie.

`editor_tool_trigger_switch` wypełnia deskryptor wzorcowego narzędzia. Jego `on_gui` interpretuje kolejny wybór encji jako źródło i bramę. Panel Nuklear dodaje/usuwa relacje, zapisuje JSON i pozwala wyzwolić źródło w PLAY. `./build/engine_editor_tool_headless` sprawdza rejestrację, ponowną inicjalizację, błędy inicjalizacji, Undo/Redo, deterministyczny round-trip, walidację encji i działanie flag/bram w PLAY.


## Produkcyjne archiwa zasobów

`AssetPackInput` przekazuje do `asset_pack_write_file` typ, znormalizowaną ścieżkę logiczną, bajty i rozmiar. Wejścia nie muszą być posortowane. `asset_pack_load` wczytuje i waliduje całe archiwum do areny wywołującego; wskaźniki są ważne do resetu lub zwolnienia areny. `asset_pack_find` wyszukuje dokładny klucz `(type,path)`. `asset_acquire_packed` kopiuje dane do `AssetRegistry`, zachowuje współdzielenie/liczniki referencji i dodaje końcowe NUL dla odbiorców tekstowych. Deweloperski hot-reload pomija wpisy pochodzące z archiwum.

```c
AssetPack pack;
AssetHandle map = ASSET_INVALID_HANDLE;
if (asset_pack_load("game.hha", &level_arena, &pack) == ENGINE_STATUS_OK)
    map = asset_acquire_packed(&registry, &pack, ASSET_TYPE_JSON, "maps/demo.json");
```

Release `engine_game --pack game.hha [report.json]` wykonuje scenariusz referencyjny. Zobacz `PRODUCTION_PIPELINE.pl.md` i `DATA_FORMATS.pl.md`.


## Pełny indeks nagłówków i pozostałe kontrakty

Ta sekcja uzupełnia szczegółowe opisy powyżej; razem indeksują wszystkie publiczne funkcje z `include/engine/`. Funkcje zwracają `ENGINE_STATUS_INVALID_ARGUMENT` dla nieprawidłowych wymaganych wskaźników/zakresów, chyba że nagłówek stanowi inaczej.

### Rdzeń, diagnostyka i ECS

- `engine_version`, `engine_abi_version` i `engine_status_string` zwracają statyczne etykiety wersji, ABI i stanu.
- `diag_init` ustawia jawny stan diagnostyki i opcjonalny zegar; `diag_log_count` zwraca liczbę zachowanych wpisów; `diag_level_name` i `diag_section_name` zwracają statyczne etykiety; `diag_stats` udostępnia liczniki/czasy sekcji; `diag_assert_msg` jest funkcją za `DIAG_ASSERT`.
- `ecs_entity_index` i `ecs_entity_generation` dekodują identyfikatory; `ecs_has_component` sprawdza aktywną przynależność bez zwracania magazynu.

### Zasoby i Save/Load

- `asset_registry_init` rezerwuje stałe wpisy na arenie. `asset_handle_valid` sprawdza typ/indeks/generację i aktywne referencje. `asset_reference_count` raportuje współdzielenie. `asset_handle_type`, `asset_handle_index` i `asset_handle_generation` dekodują uchwyt.
- `save_crc32` implementuje wspólne CRC32 zapisów i archiwów zasobów.

### Wejście, animacja i zdarzenia

- `input_action_map_clear` inicjuje pustą mapę; `input_bind` dodaje powiązanie klawiatury/gamepada; `input_configure_timing` ustawia ticki bufora/coyote; `input_init` rozpoczyna stan logiczny.
- `input_action_down`, `input_action_pressed` i `input_action_released` odczytują bieżący tick; `input_buffer_remaining` zwraca pozostały czas bufora.
- `input_script_init` rezerwuje ramki nagrania; `input_script_record` dopisuje jedną ramkę fizyczną; `input_script_rewind` resetuje odtwarzanie; `input_script_playback` zwraca kolejne ramki i zgłasza koniec.
- `animation_init` wybiera stan początkowy; `animation_current_frame` odczytuje aktywną klatkę; `animation_restart` przewija aktywny klip.
- `event_queue_init` rezerwuje stały FIFO w pamięci klatki; `event_publish` dopisuje zdarzenie z sekwencją; `event_pending_count` zwraca liczbę nieskonsumowanych; `world_flags_clear` czyści wszystkie 256 flag.

### Tilemapa, fizyka i rendering

- `tilemap_in_bounds` sprawdza współrzędne całkowite; `tilemap_get` i `tilemap_get_const` zwracają kafel warstwy do zapisu/odczytu albo `NULL`; `tile_autotile4` i `tile_autotile8` obliczają maski bez zmiany magazynu; `tilemap_validate_exit` sprawdza nawigację start–wyjście.
- `aabb_overlap` wykonuje ścisły test nakładania. `spatial_hash_init` rezerwuje kubelki/węzły; `spatial_hash_clear` opróżnia węzły bez realokacji; `spatial_hash_insert` dodaje box encji; `spatial_hash_query` zwraca unikalne encje w kolejności wstawiania.
- `render_queue_init` rezerwuje sprite’y w pamięci klatki; `render_queue_clear` rozpoczyna puste zgłoszenie, zachowując pojemność.

### Kamera i audio

- `camera_init` ustawia pozycję, viewport i granice świata; `camera_set_deadzone` ustawia tolerancję śledzenia; `camera_shake` restartuje deterministyczny shake z seedem; `camera_update` wygładza/ogranicza ruch; `camera_clamp_position` uwzględnia viewport; `camera_parallax` przelicza pozycję świata według współczynnika.
- `audio_mixer_init` rezerwuje stałe głosy; `audio_set_volume` ustawia grupę; `audio_set_master_volume` ustawia wzmocnienie główne; `audio_play` uruchamia PCM z rejestru.

### Edytor i narzędzia

- `editor_command_bus_init` rezerwuje historię; `editor_command_execute` wykonuje i zapisuje komendę, obcinając redo; `editor_command_undo`/`editor_command_redo` poruszają historię; `editor_command_can_undo`/`editor_command_can_redo` sprawdzają dostępność.
- `editor_init` tworzy stan EDIT i posiada migawkę sceny na dostarczonej arenie. `editor_pause` zatrzymuje PLAY. `editor_select_entity`, `editor_select_tile` i `editor_clear_selection` zmieniają selekcję; `editor_set_overlay` przełącza flagę debug; `editor_undo` i `editor_redo` używają magistrali stanu.
- `editor_inspector_init` rezerwuje powiązania komponentów; `editor_inspector_binding` znajduje metadane/domyślne; `trigger_switch_init` rezerwuje relacje i inicjuje stabilne ID.

### Opcjonalne adaptery Nuklear i Raylib

Te funkcje są niedostępne w buildzie samego rdzenia i nigdy nie są wymagane przez Release `engine_game`.

- `editor_nuklear_size` zwraca rozmiar nieprzezroczystego magazynu; `editor_nuklear_init`/`editor_nuklear_shutdown` zarządzają czasem życia backendu; `editor_nuklear_context` ujawnia kontekst GUI tylko aplikacji edytora; `editor_nuklear_input` zbiera wejście platformy; `editor_nuklear_render` przekazuje dane rysowania.
- `raylib_platform_init` rezerwuje nieprzezroczyste zasoby urządzenia; `raylib_platform_shutdown` je zwalnia; `raylib_platform_load_texture`, `raylib_platform_load_sound` i `raylib_platform_load_music` przesyłają poprawne zasoby rejestru.
- `raylib_platform_play_sfx` uruchamia dźwięk grupy; `raylib_platform_play_music` uruchamia/zatrzymuje strumieniowaną muzykę z opcjonalną pętlą.
