# Dokumentacja API

**English:** [API_REFERENCE.md](API_REFERENCE.md)

Aktualna wersja kontraktu: `0.3.0`, generacja ABI `0`.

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
