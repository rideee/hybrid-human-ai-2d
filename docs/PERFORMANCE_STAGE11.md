# Stage 11 Release measurements

**Polski:** [PERFORMANCE_STAGE11.pl.md](PERFORMANCE_STAGE11.pl.md)

Source: GitHub Actions run `48028212362`, commit `84aabd4`, engine `0.12.0`, `DEVELOPER=0`, no editor/Raylib, 180 ticks. GitHub-hosted runners: `windows-latest`/MSVC, `ubuntu-latest`/GCC, `macos-latest`/Clang. Times are cumulative phase totals for the complete scenario.

| Runner | Persistent bytes | Peak scratch bytes | Input µs | Physics µs | Systems µs | Render µs | Draw calls |
|---|---:|---:|---:|---:|---:|---:|---:|
| Windows / MSVC | 9824 | 1472 | below clock resolution | below clock resolution | below clock resolution | below clock resolution | 1 |
| Ubuntu / GCC | 9840 | 1472 | 131 | 116 | 96 | 103 | 1 |
| macOS / Clang | 9824 | 1472 | 251 | 164 | 107 | 147 | 1 |

All runs completed with 9 animation events, one trigger event, and verified Save/Load. These single-run hosted-CI measurements are a reference record, not a performance budget or cross-platform ranking. The portable `clock()` source has insufficient resolution for the short MSVC scenario; a future benchmark should run more iterations with a higher-resolution injected clock before establishing regression thresholds.
