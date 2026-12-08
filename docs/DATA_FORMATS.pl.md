# Formaty danych

**English:** [DATA_FORMATS.md](DATA_FORMATS.md)

## Archiwum zasobów `HHA2PAK1`, wersja 1

Wszystkie liczby są little-endian. Szesnastobajtowy nagłówek zawiera 8-bajtowy magic `HHA2PAK1`, `uint32 version` i `uint32 entry_count`. Rekord tabeli zawiera `uint32 type`, `uint32 path_length`, `uint64 data_size`, `uint64 data_offset`, `uint32 crc32`, a po nim dokładnie `path_length` bajtów ścieżki UTF-8 bez NUL. Dane znajdują się po tabeli.

Ścieżki są względne, używają `/` i odrzucają puste komponenty, `.`, `..`, backslashe, separatory dysków, bajty kontrolne i ścieżki bezwzględne. Klucz `(path,type)` jest unikalny. Writer sortuje leksykograficznie według ścieżki, a następnie numerycznego typu, dzięki czemu identyczne wejścia dają identyczne bajty. CRC32 używa tego samego wielomianu co Save/Load. Reader odrzuca zły magic/wersję, nieprawidłowe typy i ścieżki, obcięcie, offsety poza zakresem oraz błędne CRC. Maksymalny rozmiar archiwum to 256 MiB, a liczba wpisów to 4096.

Linie manifestu mają postać `type|logical/path|source/path`; puste linie i rozpoczynające się od `#` są ignorowane.

## JSON mapy rdzenia

Uproszczone wejście `tilemap_load_json` zawiera dodatnie `width`, `height`, `chunk_size`, punkty `start`/`exit` i `tiles`. Tablica wierszami ma dokładnie `width * height` numerycznych ID: 0 pusto, 1 solid, 2 one-way, 3/4 slopes, 5 blokada widzenia, 6 woda, 7 hazard. Pełny schemat mapy edytora jest odrębnym, wersjonowanym formatem pięciu warstw opisanym przy `editor_map_write_json`.

## Zapis `HHA2SAV1`

Dwudziestoczterobajtowy nagłówek zawiera magic, rozmiar nagłówka, wersję schematu, rozmiar payloadu i CRC32. Zapisywany jest wyłącznie stan dynamiczny. Atomowa podmiana używa pliku `.tmp`; kroki migracji są jawne i sekwencyjne.


## Pełny JSON mapy edytora, schemat 1

`editor_map_write_json` zapisuje `schema_version:1`, `width`, `height`, `chunk_size` i `layers`. Warstwy to `ground`, `props`, `collision_navigation`, `triggers` i `overhead`; każda jest tablicą wierszami o dokładnie `width * height` obiektach zawierających `id` i `mask`. `autotile4`/`autotile8` są odtwarzane przy wczytaniu, nie zapisywane. Reader ściśle waliduje kształt obiektów, liczby, zakresy i wersję schematu.

## JSON projektu edytora, schemat 1

`editor_project_write_json` odzwierciedla `EditorProjectData`: `entity`, `overlays`, `schema_version`, `selection_type`, `tile_layer`, `tile_x` i `tile_y`. Typy selekcji: 0 brak, 1 encja, 2 kafel. Bity overlay: grid=1, hitboxy=2, ścieżki AI=4, strefy triggerów=8, granice świateł=16. To stan widoku edytora, nie zapis gry.

## JSON trigger_switch, schemat 1

Korzeń zawiera `relations` i `schema_version`. Relacja zawiera `flag_index` (0–255), `gate`, `id`, `inverted` (0/1), `kind` (0 lever, 1 pressure plate) i `source`. ID są unikalne i stabilne; `next_id` jest odtwarzane powyżej maksymalnego wczytanego ID. Opcjonalna walidacja ECS wymaga żywych encji source/gate. Kolejność tablicy jest stabilna, a zduplikowane ID odrzucane.

## JSON struktury refleksyjnej

`json_write_struct` zapisuje tylko pola deskryptora z rekurencyjnie alfabetycznymi kluczami obiektów. `json_read_struct` wymaga każdego pola i odrzuca nieznane. Obsługiwane typy to INT, FLOAT, BOOL, STRING, VEC2, COLOR i ENUM. Limity stringów i liczb pochodzą z deskryptorów. Bufory wyjściowe i instancje należą do wywołującego.
