# Dokumentacja API

**English:** [API_REFERENCE.md](API_REFERENCE.md)

Aktualna wersja kontraktu: `0.2.0`, generacja ABI `0`.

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
