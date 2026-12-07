# Architecture

[Polish version](ARCHITECTURE.md)

## Direction

The engine is divided into an independent simulation core, a data and asset layer, and detachable development tools. World logic remains executable without a window, rendering, or physical devices.

## Build Targets

```text
engine_core (static C11) ─┬── engine_headless
                          └── engine_raylib (optional Raylib 5.5 adapter)

In subsequent stages:
engine_core ─┬── engine_headless
             ├── engine_raylib
             ├── engine_editor (Raylib + Nuklear, DEVELOPER=1)
             └── engine_game (Release, without editor or hot-reload)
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
