# Project goal: modular 2D game engine in C with an editor and LLM-First workflow

[Polish version](CEL_PROJEKTU.md)

## 1. Overarching Goal

Design, implement, and document a production-ready, modular 2D game engine in C11/C17 that enables the creation of games across different genres without changing the engine core. The engine is to combine deterministic simulation, predictable memory management, efficient rendering and audio, and a visual editor extensible with on-demand tools.

The project is to be designed from the outset for **LLM-First + Human-in-the-Loop** work: the human sets goals and accepts results, while LLMs can implement small, atomic tasks, create mechanics, maps, and tools, and independently verify the results through compilation and headless tests.

### Final Outcome

The project will be considered complete when the repository contains:

- an `engine_core` library independent of the window, GUI, and rendering;
- an `engine_editor` application with a map editor, inspector, Undo/Redo history, and tool registry;
- an `engine_headless` application for automated tests and validation without a graphics context;
- a production game target without editor code or hot-reload;
- complete modules: memory, ECS, reflection, JSON, events, input, animations, assets, tilemaps, physics, rendering, camera, audio, Save/Load, and diagnostics;
- a reference demo game confirming that all modules work together;
- deterministic data formats and an asset pipeline for development and production versions;
- a suite of automated and regression tests;
- documentation sufficient for a new LLM and user to work without knowledge of the project history.

## 2. Architectural Principles

### 2.1. Language and Code

- Primary implementation standard: C11; the project is to remain compatible with C11/C17.
- Target compilers: GCC, Clang, and MSVC.
- No C++ constructs or deep object hierarchies.
- Public contracts are located in `include/engine/*.h`; implementations are in `src/`.
- Header files do not contain function bodies except for justified mathematical micro-helpers.
- Function naming: `prefix_modulu_nazwa_akcji`, e.g. `ecs_create_entity()`.
- State is passed explicitly, primarily through `EngineContext *ctx`; no hidden global state.
- Comprehensive error handling, with no pseudocode, empty implementations, or deferred `TODO` items in a delivered stage.
- Warnings treated as errors: `-Wall -Wextra -Werror -pedantic` or the equivalent `/W4 /WX` for MSVC.

### 2.2. Memory and Determinism

- No uncontrolled `malloc`, `calloc`, `realloc`, or `free` in system code or the frame loop.
- `Persistent Engine Arena`: state that lives for the entire engine runtime.
- `Level/Scene Arena`: scene data freed as a whole when the level changes.
- `Frame/Scratch Arena`: temporary data reset every frame, with double buffering where needed.
- Fixed object pools where predictable capacity is required.
- No storing pointers to frame memory in long-lived objects.
- Simulation uses a fixed time step, 60 Hz by default, independent of the number of rendered frames.
- The order of systems, events, iteration, and data serialization must be explicit and stable.
- Determinism is verified through repeatable inputs and comparison of state after a specified number of ticks.

### 2.3. Data and Editor

- Maps and development configurations are stored in JSON.
- JSON keys are sorted alphabetically before serialization so that Git diffs are readable and repeatable.
- Every editable or serializable data structure has `FieldDescriptor`/`StructDescriptor` descriptors.
- Reflection drives the Inspector, JSON serialization, and Undo/Redo change tracking.
- The editor uses Immediate Mode GUI and is completely excluded from the production build.
- New tools implement the common `EditorTool` interface and register with `EditorToolRegistry`.
- All editing operations go through a common Command Bus and are serializable to project data.

## 3. Frozen Technology Stack

| Area | Decision |
|---|---|
| Language | C11/C17, GCC / Clang / MSVC |
| Build | CMake >= 3.20 |
| Window, 2D graphics, device input, and audio | Raylib 5.5 |
| Editor GUI | Nuklear |
| JSON | cJSON with deterministic serialization |
| Dependencies | `third_party/raylib`, `third_party/nuklear`, `third_party/cjson` |
| Tests | Headless targets and tests run through CMake/CTest |
| New libraries | Only following an explicit decision by the architect |

The `engine_core` core must not depend on Raylib or Nuklear. Platform integrations must be placed behind explicit interfaces so that the logic remains testable without a window or devices.

## 4. Target Repository Structure

```text
game_engine_root/
├── CMakeLists.txt
├── include/engine/          # Public API contracts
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

## 5. Implementation Plan

Each stage ends with a working, compiling, and verified increment. The next stage must not begin with an inconsistent API, compilation errors, or failing tests. Documentation for affected contracts is updated in the same task as the code.

### Stage 0 — Project Contract, Skeleton, and Quality Baseline

**Scope**

- [ ] Create the directory structure, `CMakeLists.txt`, and repository conventions.
- [ ] Define the `engine_core`, `engine_headless`, and ultimately `engine_editor` targets, as well as the Release game build.
- [ ] Integrate dependencies without introducing them into the headless core.
- [ ] Establish error handling, naming conventions, memory ownership, and API/data versioning rules.
- [ ] Prepare a minimal CLI test and CTest configuration.
- [ ] Create `docs/AGENTS.md`, `docs/ARCHITECTURE.md`, and an architectural decision register.
- [ ] Establish performance measurement methods and reference scenes without arbitrarily promising results before measurement.

**Acceptance Criteria**

- Clean configuration and compilation work for at least one toolchain, and the scripts do not block the others.
- `engine_headless` runs a test and returns the correct exit code.
- GUI dependencies are not required to build the core and tests.
- The LLM working rules and architecture scope are recorded in the repository.

### Stage 1 — Core, Arenas, and Deterministic Loop

**Scope**

- [ ] Implement `arena_init`, `arena_alloc`, `arena_reset`, and `arena_free`, including alignment and overflow checks.
- [ ] Add Persistent, Level, and Frame/Scratch arenas with explicit lifecycles.
- [ ] Define `EngineContext`, `engine_init`, `engine_tick`, and `engine_shutdown`.
- [ ] Implement fixed timestep, accumulator, `frame_time` clamping, and rendering interpolation.
- [ ] Support executing exactly N ticks in headless mode.
- [ ] Add a test covering 1000 frame iterations, scratch resets, and arena balance checks.

**Acceptance Criteria**

- No system heap allocations in the simulation loop.
- Tests detect capacity overflow, incorrect alignment, and use inconsistent with the arena lifecycle.
- The same number of ticks produces repeatable state regardless of the rendering loop call rate.

### Stage 2 — Diagnostics, Logging, and Profiling

**Scope**

- [ ] Add `diagnostics.h/.c` with TRACE/INFO/WARN/ERROR levels.
- [ ] Implement a ring log buffer with tick, entity, chunk, and `file:line` context.
- [ ] Add `diag_assert_msg` and consistent error reporting to the CLI.
- [ ] Add section measurements: frame, input, physics, systems, render, and editor_ui.
- [ ] Provide a readable final report and a nonzero exit code on error.

**Acceptance Criteria**

- A test failure identifies the module, context, and cause without requiring analysis of the entire codebase.
- Profiling changes neither the order nor the result of simulation.
- Logs use bounded memory and cause no allocations in the frame loop.

### Stage 3 — ECS, Reflection, and Deterministic JSON

**Scope**

- [ ] Implement Sparse Set ECS with sparse/dense arrays and O(1) operations.
- [ ] Encode an entity as `uint32_t`: 20 index bits and 12 generation bits.
- [ ] Add creation, deletion, generation validation, and component registration and iteration.
- [ ] Implement `FieldDescriptor` and `StructDescriptor` for the required field types.
- [ ] Build cJSON serialization/deserialization with validation and key sorting.
- [ ] Add tests for dangling entities, pool boundaries, dense removal, and JSON round-trip.

**Acceptance Criteria**

- An old identifier for a deleted entity does not grant access to a new entity with the same index.
- Serializing the same data twice produces identical JSON text.
- Reading after writing restores consistent data and detects invalid types or missing fields.

### Stage 4 — Events, World Flags, Input, and Animations

**Scope**

- [x] Implement a per-frame `EventQueue` allocated in the Frame Arena.
- [x] Define a stable event publishing and consumption order.
- [x] Add trigger, death, interaction, switch, and animation-frame events.
- [x] Add a 256-bit vector of global state flags.
- [x] Separate physical inputs from logical actions through an Action Map.
- [x] Add an Input Buffer, Coyote Time, and input script recording/playback.
- [x] Implement sprite sheet clips, LOOP/ONCE/PING_PONG modes, and animation states and transitions.
- [x] Emit `EVENT_ON_ANIM_FRAME` exactly once upon entering a marked frame.

**Acceptance Criteria**

- The same input script produces the same events and world state in headless mode.
- Keyboard, gamepad, and replay can drive the same logic without changes to game systems.
- Tests cover input buffer boundaries, Coyote Time, ONCE completion, and ping-pong.

### Stage 5 — Tilemaps, Chunks, Collisions, and Navigation

**Scope**

- [x] Implement Ground, Props, Collision/Navigation, Triggers, and Overhead layers.
- [x] Add 32×32 chunks as the baseline, with configurable size.
- [x] Limit processing and drawing to visible and required chunks.
- [x] Implement autotiling for 4 and 8 neighbors.
- [x] Preserve masks: solid, one-way, slope left/right, blocks sight, and water/hazard.
- [x] Add a Spatial Hash Grid, AABB with MTV, raycast, and collisions with tilemaps and 45° slopes.
- [x] Implement A* and validation of checkpoint reachability.

**Acceptance Criteria**

- Tests cover corners, chunk boundaries, one-way platforms, slopes, and map boundaries.
- The map validator returns an error for malformed JSON and an unreachable exit.
- Pathfinding and collision results are repeatable for the same scenario.

### Stage 6 — Assets, Hot-Reload, and Save/Load

**Scope**

- [x] Implement an asset registry and `AssetHandle` with type, index, and generation.
- [x] Add asset sharing, reference counting, and release on scene change.
- [x] Add `asset_acquire`, `asset_release`, and protection against use of a stale handle.
- [x] Implement hot-reload for textures, audio, tilesets, and JSON in `DEVELOPER=1`.
- [x] Separate the static map description from dynamic session state.
- [x] Implement Save/Load with `schema_version`, field validation, and CRC32.
- [x] Add safe temporary-file writing and atomic file replacement, as well as handling of corrupted saves.
- [x] Define schema migrations and a backward compatibility policy.

**Acceptance Criteria**

- A shared asset is not released while active references remain.
- Hot-reload leaves no dangling handles and does not require an editor restart.
- A corrupted or unsupported save is rejected with a clear message.
- A Save → Load test restores dynamic state without overwriting the map definition.

### Stage 7 — Rendering, Camera, and Audio

**Scope**

- [x] Integrate Raylib 5.5 exclusively in the platform layer.
- [x] Implement sprite and tile batching sorted by Z layer and texture.
- [x] Add position interpolation between ticks.
- [x] Implement the camera: smoothing, deadzone, clamp, and screen-shake.
- [x] Add SFX and music playback, PCM buffers, and a channel mixer.
- [x] Add basic volume control, audio groups, and stopping sounds on scene change.
- [x] Integrate the Asset Registry with textures and audio.

**Acceptance Criteria**

- Rendering does not change simulation state.
- The camera correctly constrains the view at map boundaries and does not affect world coordinates.
- A scene change releases or retains assets according to the reference count.
- Measurement confirms a reduced number of draw calls for the reference scene.

### Stage 8 — Editor Foundation and Command Bus

**Scope**

- [x] Integrate Nuklear only in `engine_editor` with `DEVELOPER=1`.
- [x] Add a scene view, entity/tile selection, and basic panels.
- [x] Implement the Command Bus and Undo/Redo for all editing operations.
- [x] Add EDIT, PLAY/SIMULATE, PAUSE, and Step Frame modes.
- [x] Ensure a safe return from PLAY to the editing state.
- [x] Add Grid, Hitboxes, AI Paths, Trigger Zones, and Light Bounds toggles.
- [x] Add one-command project saving to deterministic JSON.

**Acceptance Criteria**

- The Release game build contains neither Nuklear nor editor code.
- The Do → Undo → Do → Redo sequence restores the correct states.
- PLAY does not destroy the edited level data.
- Editor saves pass headless validation and produce a readable diff.

### Stage 9 — Map Editor and Dynamic Inspector

**Scope**

- [x] Add brushes: single, rectangle, flood-fill, eraser, eyedropper, and prefabs.
- [x] Add editing of layers, triggers, prefabs, and tile properties.
- [x] Generate the Inspector from `FieldDescriptor` for scalar, Vec2, Color, and Enum fields.
- [x] Support `min_val`/`max_val` limits, adding components, and deleting entities.
- [x] Record field changes as Undo/Redo commands.
- [x] Refresh autotiling and visible chunks after editing without fully reloading the map.

**Acceptance Criteria**

- A new component with descriptors receives a working UI without manually writing a panel.
- Every brush and Inspector operation is reversible and serializable.
- A large flood-fill operation is a single command and does not damage neighboring chunks.

### Stage 10 — On-Demand Tooling and Reference Tool

**Scope**

- [x] Implement `EditorTool` with `on_init`, `on_gui`, `on_shutdown`, and `user_data`.
- [x] Add `EditorToolRegistry` and a safe tool lifecycle.
- [x] Provide tools with access to the context, Command Bus, reflection, gizmos, and tilemap.
- [x] Create `tool_trigger_switch.c` for connecting levers, pressure plates, gates, and flags.
- [x] Ensure immediate serialization of relationships to JSON and validation without a restart.
- [x] Describe the pattern for adding further tools, such as dialogue, enemy waves, and patrol curves.

**Acceptance Criteria**

- An example new tool can be added without modifying internal core modules.
- Registration, shutdown, and reinitialization cause no leaks.
- Created relationships work in PLAY and after reloading the map.

### Stage 11 — Production Pipeline and Reference Vertical Slice

**Scope**

- [x] Add compilation of JSON and loose assets into versioned binary archives with CRC32.
- [x] Separate Dev and Release configurations: memory checks, hot-reload, GUI, and asset format.
- [x] Provide a static production build without the editor or hot-reload.
- [x] Create a small demo game using a map, ECS, input, animations, physics, audio, triggers, and Save/Load.
- [x] Add a scenario covering map editing, headless testing, and running the production build.
- [x] Measure memory, phase timings, and draw call counts on reference scenes.

**Acceptance Criteria**

- The demo completes the full scenario without manual fixes to generated data.
- Release correctly reads binary assets and does not require editor working files.
- Headless confirms map reachability and the deterministic result of the recorded scenario.
- Performance results are recorded together with the measurement environment; any regressions have a test or issue.

### Stage 12 — Final Documentation and Stabilization

**Scope**

- [x] Complete `docs/LLM_ENGINE_MANUAL.md` with architecture, memory, ECS, JSON, and development procedures.
- [x] Document every public header and function in `docs/API_REFERENCE.md`.
- [x] Describe data versions and schemas in `docs/DATA_FORMATS.md`.
- [x] Describe creating `EditorTool`, GUI, and Undo/Redo in `docs/TOOL_CREATION_GUIDE.md`.
- [x] Prepare `docs/USER_LLM_WORKFLOW.md` with initial prompts and an acceptance checklist.
- [x] Update `docs/AGENTS.md` and `docs/ARCHITECTURE.md` to match the actual implementation.
- [x] Perform full regression, clean-build tests, and a review of documentation consistency with the API.
- [x] Verify that a new LLM session can work using only the documentation and specified headers.

**Acceptance Criteria**

- A new LLM can add a component, system, test, and tool without guessing contracts.
- The user can build the project, run the editor, and perform validation by following the instructions.
- There are no undocumented public APIs or discrepancies between examples and data formats.
- All tests pass, and Release works independently of development files.

## 6. Definition of Done Standard for Every Task

A task is complete only when:

1. The change has one clearly defined goal and contains no unrelated refactoring.
2. Public APIs and memory ownership are described in headers.
3. The code is complete, handles errors, and contains no remaining implementation gaps.
4. C11 rules, the absence of global state, and zero heap allocations in the frame loop are maintained.
5. Editable data has reflection, validation, deterministic JSON, and Undo/Redo support where applicable.
6. Tests for the new feature and a regression test for every fixed defect have been added.
7. `engine_headless` and all other affected tests pass without errors.
8. Compilation passes with warnings treated as errors.
9. Documentation and examples have been updated together with the change.
10. The result has been reviewed by a human for alignment with the goal and architectural quality.

## 7. Testing Strategy

### Unit Tests

- arenas: alignment, reset, overflow, lifecycle;
- ECS: generations, sparse/dense, deletion, and iteration;
- reflection and JSON: types, boundaries, round-trip, text stability;
- events and flags: ordering, capacity, no duplicates;
- input and animations: buffers, states, frame events;
- tilemaps and physics: chunks, masks, AABB, slopes, raycast, A*;
- assets and Save/Load: references, generations, CRC32, versions, and corrupted files.

### Integration and Regression Tests

- run N ticks with recorded input and compare the final state;
- load map → simulate → save → reload;
- edit in editor → Undo/Redo → JSON → headless validation;
- hot-reload an asset while the editor is running;
- build Dev and Release and confirm the absence of the editor in Release;
- every defect: first reproduce it with a test, then fix it, and finally run full regression.

## 8. LLM-First + Human-in-the-Loop Workflow

1. The human selects one stage or mechanic and defines the acceptance criterion.
2. The model receives `docs/AGENTS.md`, `docs/LLM_ENGINE_MANUAL.md`, and only the relevant headers and tests.
3. The model presents a brief scope of changes, then delivers complete `.h`/`.c` files, a test, and a documentation update.
4. Automated verification includes a clean build, headless tests, and deterministic data diffs.
5. The human checks architectural consistency and the resulting behavior; code review alone does not replace tests.
6. A defect triggers the **reproduction → regression test → fix → full verification** loop.
7. After a stage, the documentation becomes the contract for the next, independent LLM session.

## 9. Scope Boundaries

- The engine is genre-agnostic; mechanics specific to a game belong in `game/`.
- Not every possible tool is built in advance — tools are created as `EditorTool` implementations in response to an actual need.
- Network multiplayer, advanced rigid-body physics, a full lighting system, and scripting are outside the core goal unless separately planned.
- New external dependencies and changes to public contracts require an explicit architectural decision.
- Hot-reload of game logic code is a development feature separate from asset hot-reload; it must not complicate or weaken the Release build.

## 10. Final Definition of Success

The engine is ready when it enables a human–LLM team to complete the entire path: **create data and mechanics → see and change them in the editor → serialize deterministically → verify automatically in headless mode → run as a production game**. This path must be repeatable, documented, and resilient to context loss between sessions, without sacrificing performance, explicit memory ownership, or separation of the core from tools.
