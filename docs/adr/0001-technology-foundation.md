# ADR 0001: Technology Foundation

[Polish version](0001-fundament-technologiczny.md)

- Status: accepted
- Date: 2026-12-07

## Context

The engine is to be developed by a human and independent LLM sessions. The highest priorities are predictability, clear contracts, automated validation, and no core dependency on the GUI.

## Decision

1. The implementation uses C11 and maintains compatibility with C11/C17.
2. CMake 3.20 is the only build configuration system.
3. `engine_core` is a static library without platform dependencies.
4. `engine_headless` is the mandatory channel for tests and diagnostics.
5. Raylib 5.5, Nuklear, and cJSON are the only planned external dependencies.
6. Raylib and Nuklear belong to the graphics layers; they must not be required by the core.
7. The public API is versioned independently of semantic versioning through ABI generation.
8. Compiler warnings are treated as errors in all in-house targets.
9. Every stage must end with compilation, tests, and up-to-date documentation.

## Consequences

Platform integrations require separate modules and adapters. Adding a dependency or changing a public contract requires an architecture review. A missing installed compiler blocks stage acceptance, even if the configuration and code have been created.
