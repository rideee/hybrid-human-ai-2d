# LLM Agent Working Guidelines

[Polish version](AGENTS.md)

## Contract Priority

Before making a change, read `PROJECT_GOAL.md`, `docs/ARCHITECTURE.en.md`, `docs/LLM_ENGINE_MANUAL.md`, the relevant headers in `include/engine/`, and the tests. Do not guess existing APIs or change public contracts without an explicit rationale and a documentation update.

## Code Standard

- Use C11 compatible with GCC, Clang, and MSVC; do not use C++.
- Name functions `prefix_modulu_nazwa_akcji`.
- Use PascalCase for primary structure types and UPPER_SNAKE_CASE for constants and enumerators.
- Public declarations are located in `include/engine/`; implementations are in `src/`.
- Do not add function bodies to headers except for justified mathematical micro-helpers.
- Pass state explicitly through context; do not introduce hidden global state.
- Handle errors and do not leave pseudocode or empty implementations.

## Memory and Simulation

- Do not use `malloc`, `calloc`, `realloc`, or `free` directly in systems or the frame loop.
- From Stage 1 onward, use only the explicit arenas and pools defined by the API.
- Do not store pointers to the Frame Arena beyond its validity lifetime.
- Simulation has a fixed time step and a stable order of systems, events, and iteration.
- The `engine_core` core must not depend on Raylib, Nuklear, an OS window, or input devices.

## Data and Editor

- JSON serialization must be deterministic, with alphabetically sorted keys.
- Serialized or editable structures require reflection descriptors.
- Editor operations must use the Command Bus and support Undo/Redo.
- Game-specific tools are created as `EditorTool` implementations, not as core extensions.

## Change Delivery Process

1. Perform small, atomic tasks without unrelated refactoring.
2. Add or update tests; for a defect, first create a regression reproduction.
3. Run a clean build and `ctest --output-on-failure` with warnings treated as errors.
4. Update documentation in the same commit.
5. Deliver every documentation change in both English and Polish. English is the default on GitHub, and the Polish version must remain equivalent in scope and currency. Do not translate API identifiers, paths, or commands.
6. Update `PROJECT_STATUS.md` and `PROJECT_STATUS.pl.md` with completed work, unresolved items, blockers, test evidence, and the published commit hash.
7. Announce every stage as “Stage X of 13 — name”. After finishing, ask for explicit user approval before starting the next stage.
8. Do not present an untested change as verified; explicitly report a missing compiler or any other blocker.

## Parallel Work

Swarm is allowed only for disjoint modules after common APIs have been established. The parent agent is responsible for contracts and integration. Each contributor has assigned files, does not modify others' modules, and delivers its own tests.
