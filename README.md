# Hybrid Human AI 2D

**Polski:** [README.pl.md](README.pl.md)

A modular 2D game engine written in C11, designed around a deterministic core, a visual editor, and an LLM-First + Human-in-the-Loop workflow.

The complete goal, scope, and delivery plan are available in [PROJECT_GOAL.md](PROJECT_GOAL.md).

## Project status

**Official release:** [v0.12.0](https://github.com/rideee/hybrid-human-ai-2d/releases/tag/v0.12.0), tag pointing to verified commit `5ad76eb`.

**Stages 0–12 are complete and verified**. Version `0.12.0` provides the deterministic C11 core, visual editor, production asset pipeline, measured vertical slice, and complete bilingual user/LLM documentation. Stage 12 implementation passed CI run `48033072819` on MSVC, GCC, and Clang.

Raylib and Nuklear are not required to build the core. Raylib 5.5 is vendored for the optional platform target; cJSON 1.7.19 is vendored for deterministic JSON.

**Playable demo:** Lantern Run is a graphical keyboard-controlled platformer with a complete level, enemy, checkpoint Save/Load, switch/gate objective, original assets, and a packed Release build. See [Lantern Run guide](docs/PLAYABLE_DEMO.md); the original headless vertical slice remains a regression test.

## Documentation

| English | Polski | Contents |
|---|---|---|
| [Project status](PROJECT_STATUS.md) | [Stan projektu](PROJECT_STATUS.pl.md) | Persistent memory, completed work, blockers, and next actions |
| [Project goal](PROJECT_GOAL.md) | [Cel projektu](CEL_PROJEKTU.md) | Vision, architecture rules, stages, and acceptance criteria |
| [Web editor plan](docs/WEB_EDITOR_PLAN.md) | [Plan edytora webowego](docs/WEB_EDITOR_PLAN.pl.md) | Eight-stage LLM-orchestrated editor migration |
| [Web editor guide](docs/WEB_EDITOR.md) | [Przewodnik edytora webowego](docs/WEB_EDITOR.pl.md) | Local startup, LLM handoff, API, security, and Stage 1 scope |
| [Playable demo plan](docs/PLAYABLE_DEMO_PLAN.md) | [Plan grywalnego demo](docs/PLAYABLE_DEMO_PLAN.pl.md) | Six-stage platformer milestone and gameplay acceptance criteria |
| [Lantern Run guide](docs/PLAYABLE_DEMO.md) | [Przewodnik Lantern Run](docs/PLAYABLE_DEMO.pl.md) | Controls, local gameplay, production archive, and verification |
| [Agent guidelines](docs/AGENTS.en.md) | [Zasady agentów](docs/AGENTS.md) | Engineering and LLM workflow rules |
| [Architecture](docs/ARCHITECTURE.en.md) | [Architektura](docs/ARCHITECTURE.md) | Module boundaries, build targets, and determinism |
| [API reference](docs/API_REFERENCE.md) | [Dokumentacja API](docs/API_REFERENCE.pl.md) | Arena ownership, core contracts, and status values |
| [Tool creation guide](docs/TOOL_CREATION_GUIDE.md) | [Tworzenie narzędzi](docs/TOOL_CREATION_GUIDE.pl.md) | EditorTool, Command Bus, gizmos, JSON, and tests |
| [Production pipeline](docs/PRODUCTION_PIPELINE.md) | [Pipeline produkcyjny](docs/PRODUCTION_PIPELINE.pl.md) | Dev/Release, packing, demo, and measurements |
| [Data formats](docs/DATA_FORMATS.md) | [Formaty danych](docs/DATA_FORMATS.pl.md) | Binary archives, maps, and saves |
| [LLM engine manual](docs/LLM_ENGINE_MANUAL.md) | [Podręcznik LLM](docs/LLM_ENGINE_MANUAL.pl.md) | Development contracts and implementation workflow |
| [User/LLM workflow](docs/USER_LLM_WORKFLOW.md) | [Workflow użytkownika i LLM](docs/USER_LLM_WORKFLOW.pl.md) | Starting prompt, acceptance, and build route |
| [ADR 0001](docs/adr/0001-technology-foundation.md) | [ADR 0001](docs/adr/0001-fundament-technologiczny.md) | Technology foundation decision |

## Requirements

- CMake 3.20 or newer;
- a C11 compiler: GCC, Clang, or MSVC;
- Git.

## Build and test

```sh
cmake -S . -B build -DENGINE_BUILD_HEADLESS=ON -DENGINE_BUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

### Visual Studio 2022 workflows

With Visual Studio 2022 Build Tools, CMake 3.25 or newer, and `cmake`/`ctest` available on `PATH`, the complete configure/build/test workflow takes one command:

```sh
# Debug: all targets, Raylib, editor, and all 18 tests
cmake --workflow --preset vs2022-debug

# Release: editor-free game, asset packer, and production tests
cmake --workflow --preset vs2022-release

# Lantern Run: graphical editor-free Release and packed-asset tests
cmake --workflow --preset vs2022-platformer-release
```

Generated files are kept in `build/vs2022-debug/`, `build/vs2022-release/`, and `build/vs2022-platformer-release/`.

Run the validator:

```sh
./build/engine_headless --self-test
./build/engine_headless --version
```

For multi-configuration builds, the executable may be located in `build/Debug/`.

## Development rules

- Read `docs/AGENTS.en.md` and `docs/ARCHITECTURE.en.md` first.
- Each change has one clear purpose and includes tests and documentation.
- Public API contracts are located only in `include/engine/`.
- The core does not depend on a GUI, Raylib, or a windowing system.
- Changes are verified, committed, and pushed to the public GitHub repository.

## License

Copyright (C) 2026 Michał Kątnik and contributors.

Hybrid Human AI 2D is free software: you can redistribute it and/or modify it under the terms of the **GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version**.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See [LICENSE](LICENSE) for the full license text.

SPDX identifier: `GPL-3.0-or-later`.
