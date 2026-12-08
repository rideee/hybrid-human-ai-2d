# Project status and memory

**Polski:** [PROJECT_STATUS.pl.md](PROJECT_STATUS.pl.md)

Last updated: **2026-12-08**
Current stage: **Web editor Stage 2 of 8 implemented and locally verified; Stage 3 awaits approval**

Overall state: **Engine `v0.12.0` released; Lantern Run playable demo implemented with local Debug/Release verification**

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
- [x] GitHub Actions run `47892618385` completed successfully for commit `8e75d12`: Windows/MSVC, Linux/GCC, and macOS/Clang all built the project and passed CTest.
- [x] Implemented Persistent, Level, and double-buffered Scratch arenas with checked alignment and capacity.
- [x] Implemented `EngineContext`, manual fixed ticks, injected-clock advancement, frame-time clamping, interpolation, and shutdown.
- [x] Added headless tests for arena contracts, scratch swapping, 1000 ticks, clock behavior, and deterministic replay.
- [x] GitHub Actions run `47894858418` passed for commit `0e6da01` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all memory and determinism tests.
- [x] Implemented fixed-capacity ring logging, source context, level filtering, and contextual assertions.
- [x] Implemented six profiling sections and integrated `frame`/`systems` measurements into every engine tick.
- [x] Added headless diagnostics tests and bilingual API documentation.
- [x] GitHub Actions run `47899222782` passed for commit `066aaab` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all diagnostic tests.
- [x] Implemented arena-backed Sparse Set ECS with generational entity IDs and swap-remove.
- [x] Added reflection descriptors and strict deterministic JSON using vendored cJSON 1.7.19.
- [x] Added ECS, round-trip, deterministic-output, and invalid-data tests with bilingual API documentation.
- [x] GitHub Actions run `47901108933` passed for commit `718da77` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all ECS and JSON tests.
- [x] Added manual CI dispatch after GitHub failed to create push runs; an initial manual run failed at startup without creating jobs, and the retry passed.
- [x] Implemented fixed-capacity FIFO events with stable sequence numbers and 256-bit world flags.
- [x] Implemented logical action mapping, input buffering, Coyote Time, and arena-backed input recording/playback.
- [x] Implemented animation states and transitions with LOOP, ONCE, PING_PONG, and unique marked-frame events.
- [x] Added gameplay determinism/boundary tests and bilingual API documentation.
- [x] GitHub Actions run `47906005695` passed for commit `5473a3c` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all gameplay tests.
- [x] Fixed compiler sign-consistency and test-isolation issues found by earlier Stage 4 CI runs.
- [x] Implemented five-layer chunked tilemaps, 4/8-neighbor autotiling, tile masks, and strict JSON map loading.
- [x] Implemented Spatial Hash Grid, AABB/MTV, one-way and 45-degree slope movement, and tile raycasts.
- [x] Implemented deterministic four-way A*, checkpoint/exit validation, and bilingual API documentation.
- [x] Added tilemap, physics, navigation, malformed JSON, and unreachable-exit headless tests.
- [x] GitHub Actions run `47913863143` passed for commit `0ee41f5` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all tilemap, physics, and navigation tests.
- [x] Fixed downward AABB tile scanning and corrected geometric expectations in tests through CI verification.
- [x] Implemented generational typed asset handles, path sharing, reference counts, and scene release.
- [x] Implemented development hot-reload for textures, audio, tilesets, and JSON without invalidating handles.
- [x] Implemented dynamic-state Save/Load with schema versions, CRC32, atomic replacement, and explicit migrations.
- [x] Added asset/save round-trip, corruption, stale-handle, migration, and hot-reload tests with bilingual documentation.
- [x] GitHub Actions run `47920999329` passed for commit `b4998ea` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all asset and Save/Load tests.
- [x] Fixed portable alignment and MSVC CRT warning compatibility during CI verification.
- [x] Implemented stable Z/texture sprite and atlas-tile batching, interpolation, culling, and draw-call measurement.
- [x] Implemented smoothing, deadzone, clamp, deterministic shake, parallax, and screen-to-world camera conversion.
- [x] Implemented fixed-capacity PCM voices, MUSIC/SFX/UI groups, volume, mono/stereo mixing, looping, saturation, and scene stopping.
- [x] Vendored Raylib 5.5 and added an opaque optional platform adapter for registry-backed textures, sounds, and streamed music.
- [x] Added render/audio headless tests and enabled optional adapter compilation in CI.
- [x] GitHub Actions run `47925837695` passed for commit `e4eeb85` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all nine tests and Raylib adapter compilation.
- [x] Corrected vendored package metadata, a camera header dependency, and the culling-aware batch-offset test during CI verification.
- [x] Implemented fixed-capacity Command Bus history, branch truncation, tile Do/Undo/Redo, and GUI-independent editor state.
- [x] Implemented EDIT/PLAY/PAUSE/Step modes with dynamic-scene snapshot restoration, entity/tile selection, and five debug overlays.
- [x] Implemented deterministic reflected project JSON and atomic editor saving.
- [x] Added the Nuklear/Raylib `engine_editor` with scene, Inspector, mode controls, brushes, and saving.
- [x] Added an editor-free `engine_game` target, Release CI check, and editor headless tests.
- [x] GitHub Actions run `47930332770` passed for commit `f14ced7` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all ten tests, the Nuklear editor build, and the editor-free Release game build.
- [x] Corrected portable editor contracts, third-party warning isolation, and private STB linkage during CI verification.
- [x] Implemented single, rectangle, flood-fill, eraser, eyedropper, and prefab brushes as undoable map operations; flood-fill is one command.
- [x] Added editing for all layers, triggers, tile properties, deterministic full-map round-trip, and autotiling/chunk refresh.
- [x] Implemented the reflected Inspector for every field type, limits, components, and entity deletion with exact ECS restoration.
- [x] GitHub Actions run `48012754075` passed for commit `96a0ea9` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all eleven tests, the editor build, and the Release game build.
- [x] Implemented `EditorTool`, tool context, gizmos, and a fixed-capacity registry with registration, reverse shutdown, and reinitialization.
- [x] Added `tool_trigger_switch.c` with stable IDs, relation Undo/Redo, ECS validation, deterministic/atomic JSON, and PLAY flag/gate execution.
- [x] Integrated the trigger_switch Nuklear panel and added a bilingual tool creation guide.
- [x] GitHub Actions run `48018978321` passed for commit `85bb871` on Windows/MSVC, Linux/GCC, and macOS/Clang, including all twelve tests, the editor build, and the Release game build.

- [x] Implemented versioned deterministic `HHA2PAK1` writer/reader, CRC32 and path validation, packed asset sharing, and hot-reload isolation.
- [x] Added `engine_pack`, demo manifest/assets, editor-free 180-tick vertical slice, map reachability, Save/Load, phase/memory/draw-call JSON measurements, and production CTest fixtures.
- [x] Added bilingual production pipeline, data format, and API documentation for version `0.12.0`.

- [x] GitHub Actions run `48027327988` passed for commit `de23d8b` on MSVC, GCC, and Clang: all 15 tests, editor build, Release packer, and packed vertical slice execution.

- [x] Added bilingual LLM/user manuals, startup prompts, acceptance workflow, complete public API name coverage, full data schemas, and updated architecture/agent guidance.
- [x] Verified 0 undocumented public function names and 0 broken local links across 26 Markdown files; recorded a documentation-only component/system/test/tool onboarding rehearsal and its non-independent-session limitation.
- [x] GitHub Actions run `48033072819` passed for commit `ef10a05` on MSVC, GCC, and Clang: all 15 tests, editor build, and packed Release execution.

- [x] Published annotated tag `v0.12.0` at `5ad76eb` and public GitHub release ID `473530364` with bilingual release notes.
- [x] Enabled local builds with Visual Studio 2022 Build Tools, MSVC, CMake/CTest, and Ninja on the development machine.
- [x] Passed the local MSVC baseline: Debug with Raylib/editor and all 15 tests, plus editor-free Release with both production tests.
- [x] Added `vs2022-debug` and `vs2022-release` CMake workflow presets for one-command local configure/build/test runs, with bilingual README instructions.
- [x] Verified both workflows from clean build directories on local MSVC: all 15 Debug tests and both Release production tests passed.
- [x] Defined a separate six-stage playable platformer milestone in `docs/PLAYABLE_DEMO_PLAN.md` and its Polish equivalent, covering interactive runtime, player/enemy gameplay, checkpoint saves, presentation, production packaging, and release acceptance.
- [x] Implemented Lantern Run in `game/platformer/` with shared deterministic gameplay, graphical Raylib runtime, keyboard controller, complete level, hazards, patrol/stomp enemy, checkpoint, switch/gate, exit, and versioned Save/Load.
- [x] Added original procedural pixel art/audio, bilingual gameplay/asset documentation, `play_demo.bat`, and a dedicated `vs2022-platformer-release` workflow using only packed assets at runtime.
- [x] Added focused platformer tests: deterministic replay, complete no-death bot playthrough, jump/stomp/objective/completion, checkpoint save round-trip, corrupted-save rejection, and packed-map validation.
- [x] Verified local Debug and Release graphical smoke launches, packed Release startup, and all three platformer tests in both configurations.
- [x] Fixed Raylib arrow-key translation found by Clang; GitHub Actions run `48065286772` passed for `d0d8b97` on MSVC, GCC, and Clang with all 18 tests.
- [x] Launched the graphical editor locally, detected and fixed invisible Nuklear labels by rendering the text layer through Raylib; verified the scene, toolbar, Inspector, and Select player interaction through screenshots.
- [x] All three local headless editor tests passed after the GUI backend fix; the interactive editor remains open for user acceptance.
- [x] Approved the local React/TypeScript/Node web editor architecture: complete editing scope, shared JSON with C, automatic synchronization, LLM tool orchestration, PL/EN, and Nuklear removal after parity.
- [x] Recorded the complete eight-stage plan in `docs/WEB_EDITOR_PLAN.md` and its Polish equivalent, including contracts, security, tests, and acceptance criteria.
- [x] Implemented web editor Stage 1 in `editor/`: React/TypeScript/Vite shell, local Node API, shared protocol, secure JSON access, deterministic atomic saves, SHA-256 revisions, LLM tool handoff, SSE activity, responsive PL/EN UI, and a working CLI example.
- [x] Verified Stage 1 locally: 6/6 server tests, TypeScript/Vite production build, ESLint, 0 npm audit vulnerabilities, real browser save/reload/navigation/PL-EN/LLM handoff with no JavaScript errors, and production API/static-asset startup. Added bilingual `docs/WEB_EDITOR.md` and `docs/WEB_EDITOR.pl.md`.
- [x] Implemented web editor Stage 2: culled Canvas 2D, pan/zoom/grid/chunks, compact Lantern Run and five-layer C schemas, layer visibility, all six brushes, tile properties, autotile inspection, 50-step exact Undo/Redo Command Bus, keyboard shortcuts, JSON fallback, village/five-layer examples, and coordinate-based LLM highlighting.
- [x] Verified Stage 2 locally: 15/15 editor tests, real browser pencil/rectangle/Undo/Redo/save, 1600×960 visual inspection, LLM village handoff, and 7/7 focused C tests on the edited saved Lantern Run level. Restored the original level afterward. Stage 2 awaits user acceptance; Stage 3 has not started.

## Not completed

- [ ] No original engine stages or `v0.12.0` release tasks remain.
- [ ] Lantern Run implementation and technical verification are complete; human gameplay acceptance and any post-acceptance demo release remain.
- [ ] Web editor Stages 1–2 are implemented and locally verified but await user acceptance. Stages 3–8 have not started; `docs/WEB_EDITOR_PLAN.md` defines the remaining work and acceptance criteria.

## Current blockers

No implementation, stage-acceptance, or local-validation blockers remain. Local tests are the basis of every stage; full CI on MSVC, GCC, and Clang runs before release or for a concrete need.

## Next proposed action

After user approval, begin **web editor Stage 3 of 8 — Scene, entities, Inspector, and prefabs** according to `docs/WEB_EDITOR_PLAN.md`. Lantern Run gameplay acceptance remains a separate open item.

## Stage register

| Stage | Name | State |
|---|---|---|
| 0 | Contracts, scaffolding, and quality baseline | Completed; CI passed on MSVC, GCC, and Clang |
| 1 | Core, arenas, and deterministic loop | Completed; CI passed on MSVC, GCC, and Clang |
| 2 | Diagnostics, logging, and profiling | Completed; CI passed on MSVC, GCC, and Clang |
| 3 | ECS, reflection, and deterministic JSON | Completed; CI run `47901108933` passed on MSVC, GCC, and Clang |
| 4 | Events, world flags, input, and animation | Completed; CI run `47906005695` passed on MSVC, GCC, and Clang |
| 5 | Tilemaps, chunks, collision, and navigation | Completed; CI run `47913863143` passed on MSVC, GCC, and Clang |
| 6 | Assets, hot-reload, and Save/Load | Completed; CI run `47920999329` passed on MSVC, GCC, and Clang |
| 7 | Rendering, camera, and audio | Completed; CI run `47925837695` passed on MSVC, GCC, and Clang |
| 8 | Editor foundation and Command Bus | Completed; CI run `47930332770` passed on MSVC, GCC, and Clang |
| 9 | Map editor and dynamic Inspector | Completed; CI run `48012754075` passed on MSVC, GCC, and Clang |
| 10 | On-Demand Tooling and reference tool | Completed; CI run `48018978321` passed on MSVC, GCC, and Clang |
| 11 | Production pipeline and vertical slice | Completed; CI run `48027327988` passed on MSVC, GCC, and Clang |
| 12 | Final documentation and stabilization | Completed; CI run `48033072819` passed on MSVC, GCC, and Clang |

## Delivery history

| Date | Commit | Result |
|---|---|---|
| 2026-12-07 | `8672302` | Stage 0 foundation, core contract, headless CLI, tests configuration, and CI |
| 2026-12-07 | `f445876` | Public repository, GPL-3.0-or-later, and bilingual documentation |
| 2026-12-07 | `1279f0b` | Persistent bilingual project memory and stage-approval protocol |
| 2026-12-07 | `8e75d12` | Project-memory publication record; CI run `47892618385` later passed on all three compilers |
| 2026-12-07 | `f2da15a` | Stage 0 acceptance recorded after verified CI |
| 2026-12-07 | `0e6da01` | Stage 1 arenas, deterministic loop, API documentation, and headless tests; CI run `47894858418` passed |
| 2026-12-07 | `76bd653` | Stage 1 acceptance recorded |
| 2026-12-07 | `066aaab` | Stage 2 diagnostics, profiling, tests, and bilingual API documentation; CI run `47899222782` passed |
| 2026-12-07 | `2bc836c` | Stage 2 acceptance recorded |
| 2026-12-07 | `aaca7f5` | Stage 3 ECS, reflection, deterministic JSON, tests, and bilingual API documentation |
| 2026-12-07 | `718da77` | Manual CI dispatch added; run `47901108933` passed on all three compilers |
| 2026-12-07 | `586cb07` | Stage 3 acceptance recorded |
| 2026-12-07 | `d0a6a31` | Stage 4 events, world flags, input, animation, tests, and bilingual API documentation |
| 2026-12-07 | `43ca01b` | Input bounds warning fix |
| 2026-12-07 | `7d51fc9` | Complete replay test-state initialization |
| 2026-12-07 | `5473a3c` | Event capacity test isolation; CI run `47906005695` passed on all three compilers |
| 2026-12-07 | `6e01098` | Stage 4 acceptance recorded |
| 2026-12-07 | `a10f61e` | Stage 5 tilemaps, collision, navigation, tests, and bilingual API documentation |
| 2026-12-07 | `0ee41f5` | Final Stage 5 physics/test corrections; CI run `47913863143` passed on all three compilers |
| 2026-12-07 | `622c324` | Stage 5 acceptance recorded |
| 2026-12-07 | `d9d6229` | Stage 6 assets, hot-reload, versioned saves, tests, and bilingual API documentation |
| 2026-12-07 | `b4998ea` | Final portable asset/save compatibility fixes; CI run `47920999329` passed on all three compilers |
| 2026-12-07 | `607aa64` | Stage 7 rendering, camera, audio, Raylib adapter, tests, and bilingual documentation |
| 2026-12-07 | `e4eeb85` | Final Stage 7 CI corrections; run `47925837695` passed on all three compilers |
| 2026-12-07 | `7372ac7` | Stage 8 editor foundation, Command Bus, Nuklear editor, tests, and bilingual documentation |
| 2026-12-07 | `f14ced7` | Final Stage 8 portability/linkage corrections; CI run `47930332770` passed on all three compilers |
| 2026-12-08 | `463ee67` | Stage 9 map brushes, full-map saving, reflected Inspector, ECS operations, and headless tests |
| 2026-12-08 | `a49703a` | Corrected brush-bound initialization and prefab test expectations after CI |
| 2026-12-08 | `96a0ea9` | Fixed swap-remove ordering during entity Undo; CI run `48012754075` passed on all three compilers |
| 2026-12-08 | `07770c3` | Stage 10 EditorTool, registry, trigger_switch, panel, PLAY tests, and JSON validation |
| 2026-12-08 | `85bb871` | Bilingual tool guide and self-retrigger regression; CI run `48018978321` passed on all three compilers |

| 2026-12-08 | `de23d8b` | Stage 11 asset packs, vertical slice, measurements, and bilingual production docs; CI run `48027327988` passed |

| 2026-12-08 | `ef10a05` | Stage 12 bilingual manuals, complete API/data index, architecture updates, and documentation validation; CI run `48033072819` passed |
| 2026-12-08 | `a70c161` | Local MSVC validation and one-command Visual Studio 2022 Debug/Release CMake workflows; 15 Debug and 2 Release production tests passed locally |
| 2026-12-08 | `567829b` | Bilingual six-stage playable platformer demo plan and milestone acceptance protocol |
| 2026-12-08 | `7d91303` | Lantern Run playable demo, original assets, production workflow, tests, launcher, and bilingual documentation |
| 2026-12-08 | `d0d8b97` | Portable arrow-key input fix; CI run `48065286772` passed on MSVC, GCC, and Clang |
| 2026-12-08 | `5fd1eec` | Approved eight-stage LLM-orchestrated web editor plan and bilingual documentation |
| 2026-12-08 | `d2f581e` | Local-first verification policy; full CI reserved for concrete need or release |
| 2026-12-08 | `c5ffc11` | Web editor Stage 1 foundation, secure JSON/revisions, LLM orchestration, PL/EN UI, 6/6 tests, production build, and bilingual guide |
| 2026-12-08 | `2bcfd61` | Web editor Stage 2 visual Canvas map workflow, six brushes, exact Undo/Redo, compact/five-layer schemas, LLM village, 15/15 editor tests, and 7/7 focused C compatibility tests |

## Update protocol

For every task:

1. Record meaningful completed work and any unresolved items.
2. Record test evidence separately from implementation; never treat queued or unavailable tests as passing.
3. Record new blockers and remove them only after verification.
4. Add the commit hash after publication.
5. At a stage start, announce **“Stage X of 13 — name”**.
6. At a stage end, summarize results and ask **“Should we start Stage X of 13?”** before beginning the next one.
7. Update both language versions in the same commit.
