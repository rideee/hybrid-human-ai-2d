# Playable 2D platformer demo plan

**Polski:** [PLAYABLE_DEMO_PLAN.pl.md](PLAYABLE_DEMO_PLAN.pl.md)

Status: **Stages 1–6 implemented and technically verified; local user gameplay acceptance pending**
Parent project: Hybrid Human AI 2D `v0.12.0`  
Delivery model: **6 stages**, each implemented, tested, documented, committed, pushed, and accepted before the next begins.

## 1. Goal

Create a small but genuinely playable platformer that demonstrates the engine through normal player interaction rather than only a prerecorded headless scenario.

The player should be able to start the game, move and jump through a handcrafted level, avoid or defeat a simple enemy, activate a switch to open a gate, reach the exit, and restore progress from a checkpoint after restarting the game.

The demo must use the existing engine without moving game-specific logic into `engine_core`. The current automated `game/demo.c` vertical slice remains intact as a regression test.

## 2. Scope

### Included

- One polished level providing approximately 5–10 minutes of first-play gameplay.
- A graphical Raylib game application with keyboard input and a fixed-timestep simulation.
- Player movement: run, jump, gravity, coyote time, jump buffering, collisions, one-way platforms, and a slope where it improves the level.
- Player animation states: idle, run, jump/fall, hurt or defeat.
- One deterministic enemy type with patrol, edge/wall response, player contact, and a simple stomp defeat mechanic.
- Hazards, player defeat, respawn, and a checkpoint.
- A switch/gate objective and an exit that completes the level.
- Camera follow with useful limits and clear visibility of nearby threats.
- Placeholder-then-final sprites, tileset, sound effects, and optional short music.
- Minimal in-game HUD and start/completion/defeat messages; no complex menu system.
- Save/Load of checkpoint and relevant progress with schema versioning and corruption handling.
- Headless deterministic gameplay tests and a production build loaded exclusively from a versioned asset pack.
- English and Polish user/developer documentation.

### Excluded unless separately approved

- Multiple levels, bosses, inventory, dialogue, procedural generation, or a complex combat system.
- Networking, multiplayer, mobile support, gamepad support, or localization of game text beyond English/Polish documentation.
- New third-party libraries.
- General-purpose engine features unrelated to the demo.
- New editor tools without a demonstrated repeated editing need; existing brushes, Inspector, triggers, and PLAY mode are used first.

## 3. Architecture and data

- Game code belongs in a dedicated `game/platformer/` directory, separate from the existing reference demo.
- A graphical executable and a headless gameplay-test executable share the same game simulation code.
- Platform/device calls remain outside deterministic game systems.
- Entities, components, events, world flags, animation, physics, assets, and saves use public engine APIs.
- Game-owned state has explicit arena ownership and fixed capacities. No frame-arena pointer escapes its lifetime.
- Map, sprites, audio, and configuration are loaded through the asset pipeline. Release does not read loose editor files.
- The simulation uses stable update ordering and replayable logical input. Rendering and measured time do not affect gameplay results.
- Any required public engine change is treated as a separately justified compatibility task with API documentation and cross-compiler tests.

## 4. Delivery stages

### Stage 1 of 6 — Playable runtime and gameplay contracts

**Implementation**

- Define the player, enemy, checkpoint, switch/gate, exit, and dynamic-save contracts.
- Add shared platformer simulation initialization/shutdown and fixed-tick entry points.
- Add graphical Raylib application startup, logical keyboard input, resize handling, and clean shutdown.
- Add headless entry points using the same simulation.

**Acceptance**

- A window opens and closes cleanly.
- Logical keyboard input reaches fixed-tick game code without device dependencies in the simulation.
- A deterministic replay produces the same initial scenario state in headless tests.
- Existing engine tests and the original vertical slice still pass.

### Stage 2 of 6 — Player controller and interactive level

**Implementation**

- Implement run, jump, gravity, coyote time, input buffering, collision response, hazards, defeat, and respawn.
- Create the first complete level layout using existing map/editing capabilities.
- Add player animation transitions and camera follow/limits.

**Acceptance**

- The level is playable from start to temporary exit with real keyboard input.
- The player cannot tunnel through solid tiles in the tested movement envelope.
- Jump buffering, coyote time, one-way platforms, respawn, and camera boundaries have automated tests.
- No gameplay outcome depends on render frame rate.

### Stage 3 of 6 — Enemy, objective, checkpoint, and Save/Load

**Implementation**

- Add the deterministic patrol enemy, wall/edge response, contact damage, stomp defeat, and stable event ordering.
- Connect the switch, world flag, gate, and level exit.
- Add checkpoint activation and versioned Save/Load of required progress.
- Handle save corruption and incompatible versions without crashing.

**Acceptance**

- The player can activate the switch, open the gate, and finish the level.
- Enemy interactions and respawn restore a valid deterministic state.
- Restarting and loading restores exactly the documented checkpoint/progress state.
- Replay, enemy-boundary, objective-order, save round-trip, and corrupted-save tests pass.

### Stage 4 of 6 — Presentation and editor-to-game workflow

**Implementation**

- Replace temporary visuals/audio with a coherent small asset set.
- Complete animation, sound, optional music, HUD, and start/completion/defeat presentation.
- Build the final map through the editor workflow and document any manual game-side setup.
- Add a custom editor tool only if existing tooling proves insufficient for a repeated task.

**Acceptance**

- The whole level is readable and playable without developer overlays.
- Visual and audio resources have documented origins and GPL-compatible redistribution terms.
- A documented editor-to-pack route reproduces the game without hand-editing generated output.
- All required triggers and gameplay references survive save/reload.

### Stage 5 of 6 — Production pipeline, balancing, and robustness

**Implementation**

- Add the demo manifest, versioned production archive, and editor-free graphical Release target.
- Tune movement, enemy placement, checkpoint placement, and level difficulty through complete playthroughs.
- Add negative-path, capacity, lifecycle, replay, and packaged-asset tests.
- Measure frame/simulation timings and memory on the development machine; investigate regressions rather than claiming universal performance.

**Acceptance**

- Release runs from the asset archive without editor, hot-reload, or loose development assets.
- The game can be completed, restarted, loaded, and exited repeatedly without invalid state.
- Headless gameplay and production tests pass locally and in CI on MSVC, GCC, and Clang.
- A graphical smoke playthrough passes locally; CI is not presented as proof of graphical interaction.

### Stage 6 of 6 — Final acceptance, documentation, and release

**Implementation**

- Perform a fresh-session documentation review and a clean rebuild.
- Complete bilingual controls, build/run, gameplay, asset-license, architecture, save-format, and troubleshooting documentation.
- Record verification evidence, known limitations, final commit hashes, and release assets.
- Publish a separately versioned demo release after user acceptance.

**Acceptance**

- A new user can build and play using only repository documentation.
- Controls, objective, checkpoint behavior, and known limitations are explicit.
- No undocumented public API names or broken local documentation links remain.
- The user accepts the playable result before the milestone is marked complete.

## 5. Required verification for every stage

1. Build and run relevant tests locally using `vs2022-debug`.
2. Run the relevant editor-free Release/production checks using `vs2022-release` or the demo-specific equivalent.
3. Preserve all existing engine tests and the original automated vertical slice.
4. Add deterministic headless regression coverage for new gameplay behavior.
5. Distinguish automated/headless evidence from manual graphical playtesting.
6. Update English and Polish documentation and both project-memory files.
7. Commit and push the accepted increment; verify GitHub Actions on MSVC, GCC, and Clang.
8. Report **“Stage X of 6 — name”** and ask for approval before starting the next stage.

## 6. Final definition of done

The milestone is complete when a user can launch the packaged game, play the level with a keyboard, interact with the enemy and objective, reach the exit, restart and restore the checkpoint, and repeat the flow without developer tools. The same gameplay rules must have deterministic automated coverage, and the production package must work without the editor or development assets.
