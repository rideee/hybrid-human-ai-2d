# Lantern Run — playable demo

**Polski:** [PLAYABLE_DEMO.pl.md](PLAYABLE_DEMO.pl.md)

Lantern Run is a short graphical platformer built on Hybrid Human AI 2D. It supplements—not replaces—the original automated vertical slice in `game/demo.c`.

## Play locally on Windows

After Visual Studio 2022 Build Tools and CMake are configured, run:

```bat
cmake --workflow --preset vs2022-platformer-release
play_demo.bat
```

`play_demo.bat` starts the Release executable with the packed asset archive. No editor, Python, or loose development assets are needed at runtime.

For a development run using loose assets:

```bat
cmake --workflow --preset vs2022-debug
build\vs2022-debug\Debug\engine_platformer.exe
```

Run graphical commands from the repository root.

## Controls

| Key | Action |
|---|---|
| A/D or Left/Right | Move |
| Space, W, or Up | Jump; release early for a shorter jump |
| E | Activate the switch near the gate |
| F5 | Save current checkpoint/progress |
| F9 | Load saved checkpoint/progress |
| R | Restart the level from the beginning |
| Esc | Exit |

## Objective

Cross the spikes, avoid the patrol enemy or jump on it, pass the checkpoint, activate the red switch with E, go through the opened gate, and reach the green exit flag. Touching spikes or the enemy from the side respawns the player at the latest checkpoint.

The checkpoint saves automatically. The versioned save stores checkpoint activation, switch/gate progress, and whether the enemy is active. Invalid or corrupted saves are ignored without crashing; the game starts with valid current state.

## Build and asset pipeline

- `game/platformer/platformer.c` contains shared fixed-tick gameplay and has no Raylib dependency.
- `tools_cli/engine_platformer.c` supplies the graphical application, camera, rendering, sound, save shortcuts, and window lifecycle.
- `tools_cli/test_platformer_headless.c` checks deterministic replay, a complete no-death bot playthrough, jumping, stomp, switch/gate, completion, checkpoint Save/Load, and corrupted-save rejection.
- `assets/platformer/maps/level01.json` uses the engine tilemap format. Gameplay marker positions are documented by named constants in `platformer.c`.
- `assets/platformer.manifest` defines the production archive. Original procedural assets and their license are documented in `assets/platformer/LICENSE.md`.
- `tools/generate_platformer_assets.py` reproduces the map and assets; regeneration is optional and requires Pillow.

Manual production commands:

```sh
cmake --build --preset vs2022-platformer-release
build/vs2022-platformer-release/Release/engine_pack assets/platformer.manifest build/vs2022-platformer-release/platformer.hha
build/vs2022-platformer-release/Release/engine_platformer --pack build/vs2022-platformer-release/platformer.hha
```

## Verification and limitations

The Debug and platformer Release workflows each run three focused platformer tests in addition to their selected existing checks. Graphical smoke launches were performed locally in both configurations, including packed Release. Automated/headless evidence does not replace human gameplay acceptance.

Current scope is one level, keyboard input, one enemy type, one checkpoint, and minimal HUD. There is no gamepad support, music, complex menu, or multi-level progression.
