# Production pipeline

**Polski:** [PRODUCTION_PIPELINE.pl.md](PRODUCTION_PIPELINE.pl.md)

## Dev and Release

Development builds use JSON and loose files through `asset_acquire`; `DEVELOPER=1` enables hot-reload, editor GUI, diagnostics, and tests. Release uses `DEVELOPER=0`, no Raylib/editor targets, and `asset_acquire_packed`. `engine_game` accepts only `--pack`; it never falls back to working assets.

## Edit to production

1. Edit `assets/maps/demo.json` or export a compatible core tilemap from the editor. Its simplified format has `width`, `height`, `chunk_size`, `start`, `exit`, and a row-major `tiles` array.
2. Add or adjust `type|logical/path|source/path` lines in `assets/demo.manifest`. Types are texture=1, audio=2, tileset=3, JSON=4.
3. Build and run the headless tests, pack, and run the vertical slice:

```sh
cmake -S . -B build-release -DENGINE_DEVELOPER=OFF -DENGINE_WITH_RAYLIB=OFF -DENGINE_BUILD_TESTS=ON
cmake --build build-release --target engine_game engine_pack --config Release
ctest --test-dir build-release -C Release -R "production_(pack|vertical_slice)" --output-on-failure
```

The two CTest steps run `engine_pack assets/demo.manifest demo.hha`, then `engine_game --pack demo.hha`, which prints the JSON report. No generated file needs manual editing.

## Reference scenario and measurements

The game validates map reachability, then executes a recorded 180-tick input sequence. It uses ECS, LOOP and ONCE animation, AABB floor collision, an exit trigger/world flag/event, packed texture and PCM data, render batching, audio mixing, and a Save/Load round trip.

The JSON report includes persistent and peak scratch bytes, cumulative input/physics/systems/render timings, draw calls, compiler, engine version, and scenario status. Timings are measurements, not deterministic values or universal performance promises. CI records the compiler/OS combination in its job name. The initial results are preserved in [PERFORMANCE_STAGE11.md](PERFORMANCE_STAGE11.md); they are not a cross-machine baseline.
