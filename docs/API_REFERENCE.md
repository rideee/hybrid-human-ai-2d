# API reference

**Polski:** [API_REFERENCE.pl.md](API_REFERENCE.pl.md)

Current contract version: `0.3.0`, ABI generation `0`.

## Memory ownership

`Arena` owns one buffer allocated only by `arena_init`. Release it with `arena_free`. Do not copy an initialized `Arena` or `ScratchArena`: copies would share the same owned pointers and could cause a double free. `EngineContext` owns its three arena values and releases them in `engine_shutdown`.

`arena_alloc` returns `NULL` for a zero size, an invalid alignment, insufficient capacity, or an invalid arena. Alignment must be a nonzero power of two. `arena_reset` invalidates all previous allocations without releasing the buffer.

`ScratchArena` owns two equal-capacity buffers. Allocations come from the active buffer. `scratch_swap` activates and resets the other buffer; pointers from the previous buffer must not be retained.

## Arena API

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

## Engine configuration

`EngineConfig` requires nonzero capacities for Persistent, Level, and each Scratch buffer. A zero `fixed_delta` selects `1/60 s`. Negative deltas are rejected. `time_source` is optional for manually driven simulations and required for `engine_advance`. `on_tick` is optional.

The clock and tick callbacks receive explicit user-data pointers. No global clock or simulation state is used.

## Engine API

```c
EngineStatus engine_init(EngineContext *ctx, const EngineConfig *config);
EngineStatus engine_tick(EngineContext *ctx);
EngineStatus engine_advance(EngineContext *ctx, size_t *ticks_executed);
double engine_interpolation_alpha(const EngineContext *ctx);
void engine_request_stop(EngineContext *ctx);
int engine_is_running(const EngineContext *ctx);
void engine_shutdown(EngineContext *ctx);
```

- `engine_init` initializes all arenas and starts the context. It cleans up partial initialization on failure.
- `engine_tick` swaps scratch buffers, invokes `on_tick`, and increments `ctx->tick` exactly once.
- `engine_advance` reads the injected clock. The first call establishes a baseline. Frame time is clamped to `0.25 s`; negative elapsed time becomes zero. It executes zero or more fixed ticks and reports their count.
- `engine_interpolation_alpha` returns `accumulator / fixed_delta` for render interpolation.
- `engine_request_stop` prevents further ticks. Ticking a stopped context returns `ENGINE_STATUS_INVALID_STATE`.
- `engine_shutdown` releases every arena and zeroes the complete context.

## Status values

| Value | Meaning |
|---|---|
| `ENGINE_STATUS_OK` | Operation succeeded |
| `ENGINE_STATUS_INVALID_ARGUMENT` | Null, zero, malformed, or otherwise invalid input |
| `ENGINE_STATUS_FAILURE` | General failure reserved for future subsystems |
| `ENGINE_STATUS_OUT_OF_MEMORY` | Initial arena allocation failed |
| `ENGINE_STATUS_INVALID_STATE` | Operation is not valid for the current context state |

## Headless validation

```sh
./build/engine_headless --self-test
./build/engine_memory_headless
```

The memory executable validates alignment, overflow rejection, reset, scratch swapping, 1000 allocation-bearing ticks, the `0.25 s` clock clamp, and deterministic replay of two 600-tick simulations.

## Diagnostics

`Diagnostics` is embedded in `EngineContext` and initialized from the same injected clock. Its ring stores 64 entries with fixed 256-byte messages. Logging, assertions, and profiling perform no heap allocation.

Each entry contains a sequence number, level, tick, entity ID, chunk coordinates, source file, line, and formatted message. `diag_log_get` reads entries chronologically. When full, the ring overwrites the oldest entry and increments `dropped_messages`.

```c
DIAG_LOG(&ctx->diagnostics, DIAG_LEVEL_INFO, "loaded %u tiles", count);
DIAG_LOG_CONTEXT(&ctx->diagnostics, DIAG_LEVEL_WARN, &source, "entity issue");
DIAG_ASSERT(&ctx->diagnostics, condition, "invalid entity %u", entity_id);
```

Levels are `TRACE`, `INFO`, `WARN`, and `ERROR`. `diag_set_minimum_level` filters lower-priority messages without consuming sequence numbers. A failed `DIAG_ASSERT` logs an error and returns zero; a successful assertion returns one.

Profiling sections are `frame`, `input`, `physics`, `systems`, `render`, and `editor_ui`. `diag_scope_begin` returns a `DiagScope`, and `diag_scope_end` records calls, last, total, and maximum seconds. Negative elapsed time is clamped to zero. Every engine tick measures `frame` and `systems` when a time source is available.

```c
DiagScope scope = diag_scope_begin(&ctx->diagnostics, DIAG_SECTION_PHYSICS);
physics_update(&ctx);
diag_scope_end(&scope);
```

`diag_clear_logs` resets only the log ring. `diag_reset_profiling` resets only section statistics. Diagnostics state is not part of the deterministic gameplay result.

Run `./build/engine_diagnostics_headless` to validate the ring, filtering, context, assertions, timing, and engine integration.
