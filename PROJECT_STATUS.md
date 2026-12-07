# Project status and memory

**Polski:** [PROJECT_STATUS.pl.md](PROJECT_STATUS.pl.md)

Last updated: **2026-12-07**  
Current stage: **Stage 0 of 13 — project contracts, scaffolding, and quality baseline**  
Overall state: **In progress; Stage 0 has not yet passed build verification**

This file is the repository's persistent project memory. Update it with every completed task, blocker, decision affecting delivery, and stage transition. Keep the Polish version equivalent.

## Completed

- [x] Defined the project goal, architecture rules, and 13 delivery stages.
- [x] Created the public GitHub repository: `rideee/hybrid-human-ai-2d`.
- [x] Added GNU GPLv3 text and the `GPL-3.0-or-later` grant and SPDX identifiers.
- [x] Established English as the default documentation language with equivalent Polish documentation.
- [x] Created the initial CMake configuration and `engine_core` static library target.
- [x] Created the `engine_headless` executable with `--self-test`, `--version`, and `--help`.
- [x] Added the initial public version and ABI contract in `include/engine/core.h`.
- [x] Added CTest definitions and GitHub Actions for MSVC, GCC, and Clang.
- [x] Added engineering guidelines, architecture documentation, and ADR 0001.
- [x] Defined rules for controlled parallel work and mandatory user approval before each new stage.
- [x] Published all current changes to `origin/main`.

## Not completed

- [ ] No local C build or test run has completed because no C compiler or `nmake` is available on the development machine.
- [ ] GitHub Actions runs for commits `8672302` and `f445876` were still queued when last checked; no CI result has been accepted.
- [ ] Stage 0 acceptance is pending successful build and test evidence.
- [ ] Stages 1–12 have not started.
- [ ] Arenas, the fixed-timestep loop, ECS, reflection, JSON, diagnostics, gameplay modules, rendering, audio, editor, and production asset pipeline are not implemented yet.

## Current blockers

1. **Local compiler unavailable:** CMake configuration stops because neither a C compiler nor `nmake` is available.
2. **CI result unavailable:** both currently recorded GitHub Actions runs remain queued. Queued is not a passing result.

## Next proposed action

After successful Stage 0 verification and explicit user approval, begin **Stage 1 of 13 — core, memory arenas, and deterministic loop**. Do not start it automatically.

## Stage register

| Stage | Name | State |
|---|---|---|
| 0 | Contracts, scaffolding, and quality baseline | In progress; verification blocked |
| 1 | Core, arenas, and deterministic loop | Not started; requires user approval |
| 2 | Diagnostics, logging, and profiling | Not started; requires user approval |
| 3 | ECS, reflection, and deterministic JSON | Not started; requires user approval |
| 4 | Events, world flags, input, and animation | Not started; requires user approval |
| 5 | Tilemaps, chunks, collision, and navigation | Not started; requires user approval |
| 6 | Assets, hot-reload, and Save/Load | Not started; requires user approval |
| 7 | Rendering, camera, and audio | Not started; requires user approval |
| 8 | Editor foundation and Command Bus | Not started; requires user approval |
| 9 | Map editor and dynamic Inspector | Not started; requires user approval |
| 10 | On-Demand Tooling and reference tool | Not started; requires user approval |
| 11 | Production pipeline and vertical slice | Not started; requires user approval |
| 12 | Final documentation and stabilization | Not started; requires user approval |

## Delivery history

| Date | Commit | Result |
|---|---|---|
| 2026-12-07 | `8672302` | Stage 0 foundation, core contract, headless CLI, tests configuration, and CI |
| 2026-12-07 | `f445876` | Public repository, GPL-3.0-or-later, and bilingual documentation |
| 2026-12-07 | `1279f0b` | Persistent bilingual project memory and stage-approval protocol |

## Update protocol

For every task:

1. Record meaningful completed work and any unresolved items.
2. Record test evidence separately from implementation; never treat queued or unavailable tests as passing.
3. Record new blockers and remove them only after verification.
4. Add the commit hash after publication.
5. At a stage start, announce **“Stage X of 13 — name”**.
6. At a stage end, summarize results and ask **“Should we start Stage X of 13?”** before beginning the next one.
7. Update both language versions in the same commit.
