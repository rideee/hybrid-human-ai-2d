# Architecture

[Polish version](ARCHITECTURE.md)

## Direction

The engine is divided into an independent simulation core, a data and asset layer, and detachable development tools. World logic remains executable without a window, rendering, or physical devices.

## Build Targets

```text
engine_core (static C11) ─┬── engine_headless
                          ├── engine_pack (production archive compiler)
                          ├── engine_game (Release, editor-free)
                          ├── engine_raylib (optional Raylib 5.5 adapter)
                          └── engine_editor_core ── engine_editor
                                                   (Raylib + Nuklear, DEVELOPER=1)
```

`engine_core` is a static library. `engine_headless` is the foundation of automated validation and returns a nonzero exit code on error. Graphics targets must not be required to build core tests.

## Module Boundaries

| Module | Responsibility | Cannot depend on |
|---|---|---|
| core | engine lifecycle, loop, arenas | GUI and rendering |
| diagnostics | logs, assertions, section measurements | editor |
| ecs | entities, generations, Sparse Set components | Raylib |
| reflection | type and field metadata | Nuklear |
| input | logical actions, buffers, replay | specific game systems |
| animation | clips, states, frame events | renderer |
| assets | handles, references, DEV hot-reload | editor |
| tilemap | layers, chunks, autotiling | GUI |
| physics | broadphase, AABB, slopes, raycast | renderer |
| save | dynamic state, versions, CRC32 | editor |
| render/audio | Deterministic queues, camera, and PCM presentation | game logic and Raylib |
| platform | Raylib texture/audio loading and device submission | simulation internals |
| editor | GUI, Command Bus, Undo/Redo, EditorTool | Release build |

## Memory

`EngineContext` owns Persistent, Level/Scene, and double-buffered Frame/Scratch arenas by value. Each arena owns one buffer allocated only during initialization. Objects must not outlive their arena, initialized arena structures must not be copied, and every fixed tick swaps and resets the scratch buffers. Detailed ownership and API contracts are in `docs/API_REFERENCE.md`.

## Determinism

A fixed simulation time step, explicit system order, safe identifier generations, and deterministic data serialization form a common contract. Headless tests replay inputs and compare the result after a specified number of ticks.

## Architectural Decisions

Decisions with a lasting impact on the project are recorded in `docs/adr/`. The first decision establishes the standard, build targets, and baseline dependencies.


## Configuration and production data flow

`ENGINE_DEVELOPER=ON` selects hot-reload and permits the editor; `ENGINE_WITH_RAYLIB=ON` adds presentation and device adapters; tests and headless validation are independently selectable. Release configures both developer and Raylib options OFF. `engine_editor_core` is built as a separate static library, but no editor object is linked into `engine_game`.

Development reads loose JSON/assets. `engine_pack` validates a manifest and writes sorted `HHA2PAK1` records with per-entry CRC32. Release loads an archive into a level arena and uses the same typed generational registry as development. Packed entries cannot be replaced by loose-file hot-reload. The game owns its map, ECS, gameplay trigger logic, input, animation, physics, render/audio submission, and dynamic save.

## Validation layers

Unit-style headless executables cover individual contracts. CTest fixtures then compile the demo manifest and execute the packed game. CI repeats this on MSVC, GCC, and Clang, builds the optional editor/adapter in Debug, and executes editor-free Release. Measurements are environment-labelled observations, not simulation inputs or determinism assertions.
