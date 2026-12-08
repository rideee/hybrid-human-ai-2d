# LLM engine manual

**Polski:** [LLM_ENGINE_MANUAL.pl.md](LLM_ENGINE_MANUAL.pl.md)

## Start here

Read `PROJECT_STATUS.md`, `PROJECT_GOAL.md`, `docs/ARCHITECTURE.en.md`, this manual, and the relevant headers/tests. English is the default documentation language; every documentation change must also update the Polish equivalent. Never infer an API from its name: inspect its declaration and implementation.

## System map

- `engine_core`: C11 static library with arenas, deterministic loop, diagnostics, ECS/reflection/JSON, events/input/animation, tilemaps/physics/navigation, assets/packs/save, and render/audio queues.
- `engine_editor_core`: GUI-independent editor state, Command Bus, map editing, Inspector, and tools. Never link it into Release.
- `engine_raylib`: optional opaque presentation/device adapter. No Raylib type leaks into core contracts.
- `engine_editor`: optional Nuklear/Raylib application, only with `DEVELOPER=1`.
- `engine_headless` and `tools_cli/test_*`: executable validation.
- `engine_pack` and `engine_game`: production packer and editor-free reference game.
- `game/`: game-specific composition and systems, not reusable core policy.

## Memory and lifetime

`Arena` owns one allocation from `arena_init` until `arena_free`; initialized arenas must not be copied. `arena_reset` invalidates all pointers. `ScratchArena` owns two buffers; `scratch_swap` resets the newly active one. `EngineContext` owns its arena values and releases them in `engine_shutdown`.

Use persistent storage for registry/configuration, level storage for maps and scene entities, and frame/scratch storage for transient queues and paths. No system or frame-loop code calls `malloc`, `calloc`, `realloc`, or `free`. Fixed-capacity pools report overflow instead of growing. CLI file loaders may allocate their explicit input arena during initialization, not per tick.

## Simulation order

Use a fixed timestep and explicit order: physical input → logical actions → gameplay intent → physics → gameplay systems/animation → stable FIFO event consumption → render/audio submission. Rendering interpolation and profiling never alter simulation. Entities and asset handles include generations; validate them after deletion/release. Avoid iteration over unordered pointers or addresses.

`EventQueue` is stable FIFO. Recreate or clear frame queues according to their contract; consumption alone does not reset `count`. `WorldFlags` holds indices 0–255. Input recording stores one `InputPhysicalState` per tick. Animation emits marked-frame events only on entry.

## Adding a component and system

1. Define a plain C struct and a unique component ID in `game/`.
2. Register its exact size/alignment with `ecs_register_component` before adding it.
3. If editable/serialized, define `FieldDescriptor[]` and `StructDescriptor`; use `offsetof`, correct field size, ranges, and enum names.
4. Add/remove with ECS APIs and check all `EngineStatus` results.
5. Implement a stateless-order function receiving explicit context/storage. Allocate scratch data from an arena.
6. Add focused headless tests for valid operation, invalid handles, pool bounds, and deterministic repeat.

## JSON and files

`json_write_struct` emits unformatted objects with recursively alphabetized keys. `json_read_struct` requires every declared field, rejects unknown fields, and validates types/ranges. For custom formats use explicit schema versions and stable array ordering. Atomic save writes `.tmp` then replaces the destination.

Do not confuse simplified `tilemap_load_json` with the full five-layer `editor_map_load_json`. Production assets use `HHA2PAK1`; `asset_acquire_packed` shares registry entries and hot-reload skips them. Saves contain dynamic state only, never static map definitions.

## Editor changes

All edits go through Command Bus and preserve complete undo/redo state. Entering PLAY snapshots dynamic scene bytes; returning to EDIT restores them. Inspector components require matching reflection descriptors and defaults. Game workflows belong in `EditorTool`, with no Nuklear/Raylib dependency in headless logic. Follow `TOOL_CREATION_GUIDE.md`.

## Delivery checklist

1. Make one atomic change and update relevant tests.
2. Build with C11 warnings as errors on MSVC, GCC, and Clang.
3. Run all CTest tests and the Release production fixtures.
4. Check `git diff --check`; remove generated reports, archives, saves, and build outputs from source changes.
5. Update English and Polish docs plus both project-memory files.
6. Commit and push every published change; distinguish implementation from verified CI evidence.
7. Announce stage boundaries and request explicit approval before the next stage.

## Commands

```sh
cmake -S . -B build -DENGINE_BUILD_HEADLESS=ON -DENGINE_BUILD_TESTS=ON -DENGINE_WITH_RAYLIB=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
cmake -S . -B build-release -DENGINE_DEVELOPER=OFF -DENGINE_WITH_RAYLIB=OFF -DENGINE_BUILD_TESTS=ON
cmake --build build-release --target engine_game engine_pack --config Release
ctest --test-dir build-release -C Release -R "production_(pack|vertical_slice)" --output-on-failure
```

For multi-config generators executables may be under `Debug/` or `Release/`. If no local compiler exists, use GitHub Actions and report that limitation instead of claiming local verification.
