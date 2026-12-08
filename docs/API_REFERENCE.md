# API reference

**Polski:** [API_REFERENCE.pl.md](API_REFERENCE.pl.md)

Current contract version: `0.12.0`, ABI generation `0`.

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

## Sparse Set ECS

`Entity` is a `uint32_t`: bits 0–19 contain the index and bits 20–31 the nonzero generation. `ecs_init` reserves entity, free-list, and pool metadata from a caller-owned `Arena`. `ecs_register_component` reserves sparse indices, dense entity IDs, and dense component bytes from the same arena. No ECS operation allocates from the heap.

```c
Ecs ecs;
Entity player;
Transform transform = {0};
ecs_init(&ecs, &ctx.level_arena, 1024, 16);
ecs_register_component(&ecs, COMPONENT_TRANSFORM, sizeof(Transform), _Alignof(Transform));
player = ecs_create_entity(&ecs);
ecs_add_component(&ecs, player, COMPONENT_TRANSFORM, &transform);
```

- `ecs_create_entity` returns `ECS_INVALID_ENTITY` at capacity.
- `ecs_destroy_entity` removes every component, advances the generation, and recycles the index.
- `ecs_entity_alive` rejects stale generations.
- `ecs_add_component` rejects duplicates; `ecs_get_component` provides O(1) access.
- `ecs_remove_component` uses swap-remove and updates the moved entity's sparse index.
- `ecs_component_count` returns the dense count for a registered pool.

Initialized `Ecs` storage belongs to its arena. Resetting or freeing that arena invalidates the entire ECS; do not copy it or retain component pointers after structural changes.

## Reflection and deterministic JSON

`FieldDescriptor` describes a field name, type, byte offset, size, range, and optional enum metadata. Supported types are `INT`, `FLOAT`, `BOOL`, `STRING`, `VEC2`, `COLOR`, and `ENUM`. `StructDescriptor` groups fields for a C structure.

`json_write_struct` emits unformatted JSON with alphabetically sorted keys, including nested vector and color objects. Repeating a write of the same data produces identical text. `json_read_struct` requires all declared fields and rejects unknown or duplicate fields, malformed values, invalid types, out-of-range numbers, and overlong strings.

```c
EngineStatus status = json_write_struct(&CHARACTER_DESCRIPTOR, &stats, buffer, sizeof(buffer));
status = json_read_struct(&CHARACTER_DESCRIPTOR, buffer, strlen(buffer), &restored);
```

`ENGINE_STATUS_VALIDATION_ERROR` reports invalid JSON or schema mismatch. `ENGINE_STATUS_BUFFER_TOO_SMALL` reports insufficient output capacity. cJSON 1.7.19 is vendored under its MIT license. Its allocations are confined to JSON parsing/printing outside the simulation tick; the caller supplies the persistent output buffer.

Run `./build/engine_ecs_json_headless` for generation, sparse/dense, round-trip, determinism, and validation tests.


## Events and world flags

`EventQueue` is initialized from the current Frame/Scratch arena with fixed capacity. Publishing appends an event with a monotonically increasing sequence number. `event_peek` and `event_consume` preserve FIFO order; consumption advances a cursor and never returns the same event twice. `event_queue_clear` resets the queue for a new frame. Built-in types cover triggers, death, interaction, switches, and marked animation frames; values from `ENGINE_EVENT_USER` upward are game-specific.

`WorldFlags` contains exactly 256 bits. `world_flags_set`, `world_flags_toggle`, and `world_flags_get` use stable indices from 0 through 255. Out-of-range mutation returns `ENGINE_STATUS_INVALID_ARGUMENT`.

## Input, buffering, and replay

`InputActionMap` maps up to four keyboard or gamepad controls to each of 64 logical actions. Gameplay reads actions rather than physical controls. `input_update` is called exactly once per fixed tick and derives down, pressed, released, and buffer state. A press fills the configured input buffer; older buffer values age before new presses are inserted. `input_consume_buffer` prevents reuse after the game accepts an action.

Coyote Time is also tick-based. Call `input_update_coyote` with a nonzero grounded value to refresh the configured interval. Leaving the ground lets `input_update` age it; `input_can_use_coyote` reports remaining ticks.

`InputScript` stores complete `InputPhysicalState` frames in caller-provided arena storage. Recording and sequential playback use identical `input_update` logic, so keyboard, gamepad, and replay can drive the same game systems. Playback past the recording returns `ENGINE_STATUS_INVALID_STATE`.

## Animations

An `AnimationClip` references sprite-sheet frames with nonzero durations measured in ticks. Modes are `ANIMATION_LOOP`, `ANIMATION_ONCE`, and `ANIMATION_PING_PONG`. `AnimationController` selects named states through `animation_request_state`; requesting the active state is a no-op, while changing states restarts the new clip.

`animation_update` advances one tick and publishes `ENGINE_EVENT_ON_ANIM_FRAME` exactly once when entering a marked frame. ONCE stops on its last frame and sets `finished`; LOOP wraps; PING_PONG reverses at endpoints without duplicating an endpoint. Callers must provide a valid event queue when marked frames are used.

Run `./build/engine_gameplay_headless` for FIFO/capacity, all 256 flag positions, input-buffer and Coyote boundaries, keyboard/gamepad replay determinism, state transitions, LOOP, ONCE completion, PING_PONG order, and animation-event uniqueness.


## Tilemaps, chunks, and autotiling

`Tilemap` stores Ground, Props, Collision/Navigation, Triggers, and Overhead layers in arena-owned, row-major arrays. The default chunk baseline is 32×32; `tilemap_init` accepts another size from 1 through 256. Out-of-bounds access returns `NULL`. `tilemap_set` dirties the containing and neighboring chunks so edges autotile correctly.

`tilemap_process_visible_chunks` processes only dirty chunks intersecting a required tile rectangle and returns their count. Ground and Props receive four-neighbor masks in bits 0–3 (north/east/south/west) and diagonal bits 4–7 for eight-neighbor autotiling.

Tile flags are `SOLID`, `ONE_WAY`, `SLOPE_LEFT`, `SLOPE_RIGHT`, `BLOCKS_SIGHT`, `WATER`, and `HAZARD`. `tilemap_load_json` validates width, height, chunk size, exactly `width*height` numeric collision tiles, start, and exit. IDs 0–7 represent empty, solid, one-way, left/right slope, sight blocker, water, and hazard. It rejects malformed data and an unreachable exit.

## Spatial hash and collision

`SpatialHash` uses fixed arena-owned bucket and node storage. Insertion adds an entity's AABB to every overlapped unit cell. Queries return unique entities in insertion order and never exceed caller capacity. Clear and reinsert after movement.

`aabb_mtv` returns the minimum translation normal and depth for overlapping boxes. `physics_move_aabb` resolves X then Y against Collision/Navigation tiles. One-way tiles collide only while moving down from above. Right slopes rise toward the right, left slopes toward the left; their walking surface is 45 degrees. The result reports axis contacts, grounding, one-way contact, and slope contact.

`physics_raycast` performs deterministic grid traversal from an origin along a direction for a caller-selected tile mask. Direction is normalized internally. The hit contains tile coordinates, position, surface normal, and distance.

## Navigation

`navigation_find_path` uses four-way A* on non-solid Collision/Navigation cells. Neighbor order is up, left, right, down; equal scores select the lowest linear tile index. Paths include both start and goal and use caller-provided scratch storage. `navigation_validate_checkpoints` verifies each consecutive segment and rewinds scratch between segments. Missing paths return `ENGINE_STATUS_VALIDATION_ERROR`.

Run `./build/engine_tilemap_physics_headless` for corners, chunk boundaries, autotiling, MTV, spatial deduplication, one-way platforms, slopes, raycasts, map bounds, deterministic A*, checkpoint reachability, malformed JSON, and unreachable exits.


## Asset registry and hot-reload

`AssetRegistry` stores fixed entries in a caller-owned arena. `AssetHandle` packs an 8-bit type, 12-bit index, and 12-bit generation. Supported types are texture, audio, tileset, and JSON. `asset_acquire` shares an active path/type entry and increments its reference count. `asset_release` invalidates the entry only after the last reference is released; `asset_release_scene` releases every active entry.

Released generations are preserved across slot reuse, so stale handles cannot become valid again. `asset_data` returns current bytes and size only for a live handle. Assets own arena storage until the whole arena is reset; reload allocates replacement storage and never exposes a dangling pointer through a handle.

With `ENGINE_DEVELOPER=ON` (`DEVELOPER=1`), `asset_hot_reload` reloads changed active files. A nonzero `force_all` bypasses timestamp checks. Handles and references remain stable across reload. Production builds return `ENGINE_STATUS_INVALID_STATE` and do not perform hot-reload.

## Save/Load, CRC32, and migrations

Save files contain only caller-provided dynamic state, never the static map definition. The fixed binary header contains magic, header size, `schema_version`, payload size, and CRC32. `save_write_file` writes `path.tmp`, flushes and closes it, then atomically replaces the destination with the platform replacement operation. Existing saves are preserved if writing fails before replacement.

`save_read_file` validates magic, sizes, nonzero version, and CRC before returning arena-owned payload. Corruption, truncation, unsupported newer versions, and missing migrations return `ENGINE_STATUS_VALIDATION_ERROR`. Each migration converts exactly one version to the next through `SaveMigrationStep`; backward compatibility therefore requires an explicit, tested step for every supported old version. Current new saves should use the current game schema version.

Run `./build/engine_assets_save_headless` for sharing, stale handles, scene release, forced hot-reload, dynamic-state round-trip without map mutation, CRC corruption, unsupported versions, and v1-to-v2 migration.


## Rendering and interpolation

`RenderQueue` uses caller-provided Frame Arena storage. `render_queue_push` assigns a monotonically increasing sequence, and `render_queue_finish` performs stable insertion sorting by Z, texture handle, then sequence. The sort groups adjacent sprites into texture/Z batches without reordering equal-layer content nondeterministically. `RenderSprite.source` selects an atlas/tile region; zero width and height select the full texture.

`render_interpolate` clamps alpha to 0–1 and returns an interpolated value without modifying either simulation position. `render_measure` culls sprites against an AABB view and reports visible/culled counts and draw-call groups. Optional batch offset/count arrays describe the visible spans. Rendering never writes ECS, physics, or gameplay state.

## Camera

`Camera2D` supports exponential smoothing, a target deadzone, zoom-aware map clamping, deterministic xorshift screen shake, and parallax factors. Maps smaller than the viewport are centered. `camera_render_position` adds shake only to the presentation position; simulation coordinates are unchanged. `camera_screen_to_world` includes viewport centering, zoom, and shake.

## PCM audio

`AudioMixer` owns a fixed voice array in a caller-provided arena. Voices reference live `ASSET_TYPE_AUDIO` handles and caller-owned interleaved signed 16-bit PCM. The PCM must remain valid while playing. `audio_mix` supports mono/stereo input and output, duplicates mono to stereo, averages stereo to mono, applies master/group volumes, loops or finishes voices, and saturates mixed samples to `int16_t`. Invalidated assets silence and stop their voices.

Groups are `MUSIC`, `SFX`, and `UI`. Volumes are clamped to 0–1. `audio_stop_group` stops one group; call `audio_stop_scene` before `asset_release_scene` during scene transitions. Mixing does not modify gameplay state.

## Optional Raylib 5.5 platform

Configure with `-DENGINE_WITH_RAYLIB=ON` to build `engine_raylib`. The default build and all headless tests require no graphics/audio device. `RaylibPlatform` is opaque and contains no Raylib type in the public API. Allocate it from persistent storage using `raylib_platform_size`, initialize it with an arena and live `AssetRegistry`, and shut it down before releasing that storage.

The adapter loads textures, sounds, and music from current registry bytes using each asset path's extension. `raylib_platform_draw` submits a finalized queue inside Raylib 2D camera mode, using the same culling and Z/texture grouping as `render_measure`. SFX/UI use `Sound`; music uses streamed `Music`. Apply mixer volumes with `raylib_platform_set_volumes`, pump music with `raylib_platform_update_audio`, and stop playback with `raylib_platform_stop_scene` before scene asset release. After an asset hot-reload, call `raylib_platform_unload` and the appropriate load function to refresh GPU/audio data. Raylib 5.5 is vendored under its zlib license.

Run `./build/engine_render_audio_headless` for ordering, atlas batching, culling, interpolation, camera bounds, deadzone, deterministic shake, parallax, coordinate conversion, PCM channels, groups, volume, looping, saturation, scene stop, and stale-handle tests. CI also compiles the optional adapter on MSVC, GCC, and Clang.


## Editor foundation and Command Bus

`engine_editor_core` contains GUI-independent editor logic and is not linked into `engine_core` or `engine_game`. `EditorCommand` supplies persistent `execute`/`undo` callbacks and user data. `EditorCommandBus` stores a fixed history in a caller-provided arena. Executing after Undo truncates the redo branch; failed actions do not advance history, and a full history rejects the command before execution.

`editor_edit_tile` is the map-editing path: it captures the previous tile, executes through the bus, and supports Undo/Redo without exposing a second mutation route in the editor. Selection changes and overlay toggles are view state rather than world-edit commands.

`EditorState` starts in EDIT. `editor_enter_play` snapshots the caller-provided dynamic scene bytes. PLAY advances through `editor_advance`; PAUSE allows exactly one callback through `editor_step_frame`; `editor_resume` continues PLAY. `editor_return_to_edit` restores the snapshot and leaves the edited map and command history intact. World-edit and history functions reject calls outside EDIT.

`EditorSelection` identifies an entity or tile/layer. Overlay bits cover Grid, Hitboxes, AI Paths, Trigger Zones, and Light Bounds. `editor_project_write_json` serializes schema version, selection, and overlays through `EDITOR_PROJECT_DESCRIPTOR`; `editor_save_project` atomically saves the deterministic JSON with sorted keys.

## Nuklear editor and Release game

With `ENGINE_WITH_RAYLIB=ON`, `ENGINE_BUILD_EDITOR=ON`, and `ENGINE_DEVELOPER=ON`, CMake builds `engine_editor`. Nuklear appears only in its support target and executable. The editor provides a tile scene, entity/tile selection, Inspector, mode controls, Step Frame, Undo/Redo, tile brushes, overlay toggles, and one-command project saving. `EditorNuklear` is opaque; its vertex conversion and Raylib input/render backend remain outside the core.

`engine_game` links only `engine_core`. CI configures and builds this target with `ENGINE_DEVELOPER=OFF`, `ENGINE_WITH_RAYLIB=OFF`, and tests disabled, verifying that neither editor nor Nuklear is required by the Release game.

Run `./build/engine_editor_headless` for command branching, tile Do/Undo/Redo, PLAY snapshot restoration, PAUSE and Step, selection, all overlays, JSON validation/determinism, and atomic save tests.


## Map editor and dynamic Inspector

`editor_apply_brush` applies a single tile, rectangle, four-way flood-fill, eraser, or prefab as one command. `start` and `end` must identify tiles in the map; rectangle corners may be supplied in either order. The eraser writes a zeroed `Tile`. `EditorPrefab` contains one tile for each of the five layers and is stamped at `start`. Optional `changed_tiles` returns the number of tiles actually modified. A no-op does not consume a history entry. `editor_pick_tile` implements the pipette without changing the map or history.

Each brush command stores previous and next tiles in the history arena. Flood-fill allocates its transient queue and visited set in the same arena, so it requires memory proportional to map size. Do/Undo/Redo marks only edited chunks and their neighbors dirty, then recalculates autotiling in the operation rectangle expanded by one tile. `editor_edit_tile` uses the same refresh behavior.

```c
uint32_t changed;
TilePoint from = {4, 4};
TilePoint to = {12, 9};
editor_apply_brush(&editor, &map, EDITOR_BRUSH_RECTANGLE,
                   TILE_LAYER_GROUND, from, to, &tile, NULL, &changed);
```

`editor_map_write_json` writes `schema_version`, dimensions, chunk size, and all layers in stable order. Object keys are alphabetical; each tile contains `id` and `mask`, while autotiling is reconstructed during loading. `editor_map_load_json` strictly checks the version, layer names and lengths, and field ranges, initializes the map in the caller's arena, and recalculates autotiling. `editor_save_map` writes `path.tmp` and atomically replaces the destination. The editor map format is distinct from the older, simplified `tilemap_load_json` input.

`EditorInspector` binds registered ECS components to `StructDescriptor` metadata and immutable defaults. Descriptor size must match the ECS pool, and every field must fit inside the structure. `editor_inspector_register` gives a new component UI without handwritten panels. `editor_inspector_edit_field` supports `INT`, `FLOAT`, `BOOL`, `STRING`, `VEC2`, `COLOR`, and `ENUM`; it validates type sizes, `min_val`/`max_val`, string lengths, and enum-name ranges. Every edit stores the previous and next complete component in one Undo/Redo command.

`editor_inspector_add_component` uses defaults, while `editor_inspector_remove_component` preserves previous bytes. `editor_inspector_delete_entity` removes an entity and its components; Undo restores the same identifier and generation, all components, dense/sparse ordering, free-index metadata, and selection. As with the entire Command Bus, operations must be undone in reverse history order.

The Nuklear editor exposes layer selection, every brush, two-click rectangles, `id`/`mask` properties, the generated Inspector, and component/entity add, remove, and delete operations. `Save all` writes both the editor project and full map. Run `./build/engine_editor_map_headless` to check cross-chunk flood-fill, every field type, limits, prefabs, deterministic map round-trip, and exact ECS restoration.


## On-Demand Tooling and trigger_switch

`EditorTool` defines a name, `on_init`, `on_gui`, `on_shutdown`, and explicit `user_data`. All callbacks are required. `EditorToolContext` provides the engine context, `EditorState` with the Command Bus, ECS, Inspector reflection, gizmos, and tilemap without exposing Nuklear. `EditorGizmos` contains line and rectangle callbacks with their own `user_data`.

`editor_tool_registry_init` reserves a fixed tool count in an arena. `editor_tool_register` rejects missing callbacks, empty or duplicate names, and overflow; a tool is added only after successful `on_init`. `editor_tool_run_gui` follows registration order. `editor_tool_registry_shutdown` calls `on_shutdown` in reverse order, is idempotent, and permits reinitialization. The registry does not own external `user_data`; each tool cleans up resources in its callbacks.

`TriggerSwitchGraph` stores fixed-capacity relations with stable IDs. `TriggerSwitchRelation` connects a lever/pressure-plate source, gate entity, world flag 0–255, and optional inversion. `trigger_switch_add` and `trigger_switch_remove` operate only in EDIT, use the Command Bus, and restore array order on Undo. `trigger_switch_validate` checks types, flags, unique IDs, and optionally live ECS entities.

`trigger_switch_write_json` and `trigger_switch_save` write relations and `schema_version` with alphabetical keys; file saving is atomic. `trigger_switch_load_json` validates data, reconstructs `next_id`, and can check entities without an editor restart. `trigger_switch_update` handles initially pending events: a lever toggles its flag on INTERACTION/SWITCH, a pressure plate sets it from the TRIGGER value, and inversion reverses the result. Every activation publishes an `ENGINE_EVENT_SWITCH` addressed to the gate. Events generated during the pass remain pending for the next call, preventing same-phase loops.

`editor_tool_trigger_switch` fills the reference tool descriptor. Its `on_gui` interprets successive entity selections as source and gate. The Nuklear panel adds/removes relations, saves JSON, and can pulse the source in PLAY. `./build/engine_editor_tool_headless` checks registration, reinitialization, initialization failures, Undo/Redo, deterministic round-trip, entity validation, and PLAY flag/gate behavior.


## Production asset packs

`AssetPackInput` supplies a type, normalized logical path, bytes, and size to `asset_pack_write_file`. Inputs may be unsorted. `asset_pack_load` reads and validates the complete archive into a caller-owned arena; its pointers remain valid until that arena is reset or freed. `asset_pack_find` locates an exact `(type,path)` key. `asset_acquire_packed` copies the payload into an `AssetRegistry`, preserves sharing/reference counts, and adds a trailing NUL for text consumers. Packed entries are skipped by development hot-reload.

```c
AssetPack pack;
AssetHandle map = ASSET_INVALID_HANDLE;
if (asset_pack_load("game.hha", &level_arena, &pack) == ENGINE_STATUS_OK)
    map = asset_acquire_packed(&registry, &pack, ASSET_TYPE_JSON, "maps/demo.json");
```

Release `engine_game --pack game.hha [report.json]` executes the reference scenario. See `PRODUCTION_PIPELINE.md` and `DATA_FORMATS.md`.


## Complete header index and remaining contracts

This section complements the detailed contracts above; together they index every public function in `include/engine/`. All functions return `ENGINE_STATUS_INVALID_ARGUMENT` for invalid required pointers/ranges unless their header states otherwise.

### Core, diagnostics, and ECS

- `engine_version`, `engine_abi_version`, and `engine_status_string` return static version, ABI, and status labels.
- `diag_init` installs explicit diagnostics state and an optional clock; `diag_log_count` returns retained entries; `diag_level_name` and `diag_section_name` return static labels; `diag_stats` exposes section counters/timings; `diag_assert_msg` is the function behind `DIAG_ASSERT`.
- `ecs_entity_index` and `ecs_entity_generation` decode identifiers; `ecs_has_component` tests live membership without returning storage.

### Assets and Save/Load

- `asset_registry_init` reserves fixed entries in an arena. `asset_handle_valid` checks type/index/generation and active references. `asset_reference_count` reports sharing. `asset_handle_type`, `asset_handle_index`, and `asset_handle_generation` decode a handle.
- `save_crc32` implements the common CRC32 used by saves and asset packs.

### Input, animation, and events

- `input_action_map_clear` initializes an empty map; `input_bind` adds a keyboard/gamepad binding; `input_configure_timing` sets buffer/coyote ticks; `input_init` starts logical state.
- `input_action_down`, `input_action_pressed`, and `input_action_released` query the current tick; `input_buffer_remaining` reports buffered press lifetime.
- `input_script_init` reserves recorded frames; `input_script_record` appends one physical frame; `input_script_rewind` resets playback; `input_script_playback` returns sequential frames and reports exhaustion.
- `animation_init` selects an initial state; `animation_current_frame` reads the active frame; `animation_restart` rewinds the active clip.
- `event_queue_init` reserves fixed FIFO storage in frame memory; `event_publish` appends a sequenced event; `event_pending_count` is unconsumed count; `world_flags_clear` clears all 256 flags.

### Tilemap, physics, and rendering

- `tilemap_in_bounds` validates integer coordinates; `tilemap_get` and `tilemap_get_const` return mutable/read-only layer tiles or `NULL`; `tile_autotile4` and `tile_autotile8` calculate masks without changing storage; `tilemap_validate_exit` checks start-to-exit navigation.
- `aabb_overlap` performs a strict overlap test. `spatial_hash_init` reserves buckets/nodes; `spatial_hash_clear` empties nodes without reallocating; `spatial_hash_insert` adds one entity box; `spatial_hash_query` returns unique entities in insertion order.
- `render_queue_init` reserves sprite storage in frame memory; `render_queue_clear` starts an empty submission while retaining capacity.

### Camera and audio

- `camera_init` configures position, viewport, and world bounds; `camera_set_deadzone` sets follow tolerance; `camera_shake` restarts seeded deterministic shake; `camera_update` smooths/clamps motion; `camera_clamp_position` applies viewport-aware bounds; `camera_parallax` converts a world position using a factor.
- `audio_mixer_init` reserves fixed voices; `audio_set_volume` sets one group; `audio_set_master_volume` sets master gain; `audio_play` starts registry-backed PCM.

### Editor and tools

- `editor_command_bus_init` reserves history; `editor_command_execute` executes and records a command, truncating redo; `editor_command_undo`/`editor_command_redo` move history; `editor_command_can_undo`/`editor_command_can_redo` query availability.
- `editor_init` creates EDIT state and owns its scene snapshot in the supplied arena. `editor_pause` freezes PLAY. `editor_select_entity`, `editor_select_tile`, and `editor_clear_selection` update selection; `editor_set_overlay` toggles a debug flag; `editor_undo` and `editor_redo` dispatch through the state bus.
- `editor_inspector_init` reserves component bindings; `editor_inspector_binding` finds metadata/defaults; `trigger_switch_init` reserves relation storage and initializes stable IDs.

### Optional Nuklear and Raylib adapters

These functions are unavailable in a core-only build and are never required by Release `engine_game`.

- `editor_nuklear_size` returns opaque storage size; `editor_nuklear_init`/`editor_nuklear_shutdown` manage backend lifetime; `editor_nuklear_context` exposes the GUI context only to the editor application; `editor_nuklear_input` collects platform input; `editor_nuklear_render` submits draw data.
- `raylib_platform_init` reserves opaque device/resource caches; `raylib_platform_shutdown` unloads them; `raylib_platform_load_texture`, `raylib_platform_load_sound`, and `raylib_platform_load_music` upload valid registry assets.
- `raylib_platform_play_sfx` starts a grouped sound; `raylib_platform_play_music` starts/stops streamed music with optional looping.
