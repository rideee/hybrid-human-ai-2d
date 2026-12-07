# Hybrid Human AI 2D

**Polski:** [README.pl.md](README.pl.md)

A modular 2D game engine written in C11, designed around a deterministic core, a visual editor, and an LLM-First + Human-in-the-Loop workflow.

The complete goal, scope, and delivery plan are available in [PROJECT_GOAL.md](PROJECT_GOAL.md).

## Project status

**Stage 1 — core, memory arenas, and deterministic loop — is complete and verified**. The sources contain arena allocators, a fixed-timestep `EngineContext`, the `engine_core` library, and headless validation executables. Stages 0 and 1 passed CI on MSVC, GCC, and Clang; Stage 2 awaits approval.

Further modules will be added according to the stages in the plan. The editor, Raylib, Nuklear, and cJSON are not yet required to build the core.

## Documentation

| English | Polski | Contents |
|---|---|---|
| [Project status](PROJECT_STATUS.md) | [Stan projektu](PROJECT_STATUS.pl.md) | Persistent memory, completed work, blockers, and next actions |
| [Project goal](PROJECT_GOAL.md) | [Cel projektu](CEL_PROJEKTU.md) | Vision, architecture rules, stages, and acceptance criteria |
| [Agent guidelines](docs/AGENTS.en.md) | [Zasady agentów](docs/AGENTS.md) | Engineering and LLM workflow rules |
| [Architecture](docs/ARCHITECTURE.en.md) | [Architektura](docs/ARCHITECTURE.md) | Module boundaries, build targets, and determinism |
| [API reference](docs/API_REFERENCE.md) | [Dokumentacja API](docs/API_REFERENCE.pl.md) | Arena ownership, core contracts, and status values |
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
