# Pomiary Release Etapu 11

**English:** [PERFORMANCE_STAGE11.md](PERFORMANCE_STAGE11.md)

Źródło: GitHub Actions `48028212362`, commit `84aabd4`, silnik `0.12.0`, `DEVELOPER=0`, bez edytora/Raylib, 180 ticków. Hostowane runnery: `windows-latest`/MSVC, `ubuntu-latest`/GCC, `macos-latest`/Clang. Czasy są łącznymi sumami faz dla całego scenariusza.

| Runner | Bajty trwałe | Szczyt scratch (B) | Input (µs) | Physics (µs) | Systems (µs) | Render (µs) | Draw calls |
|---|---:|---:|---:|---:|---:|---:|---:|
| Windows / MSVC | 9824 | 1472 | poniżej rozdzielczości zegara | poniżej rozdzielczości zegara | poniżej rozdzielczości zegara | poniżej rozdzielczości zegara | 1 |
| Ubuntu / GCC | 9840 | 1472 | 131 | 116 | 96 | 103 | 1 |
| macOS / Clang | 9824 | 1472 | 251 | 164 | 107 | 147 | 1 |

Wszystkie uruchomienia zakończyły się z 9 zdarzeniami animacji, jednym triggerem i zweryfikowanym Save/Load. Te pojedyncze pomiary na hostowanym CI są zapisem referencyjnym, a nie budżetem wydajności ani rankingiem platform. Przenośny zegar `clock()` ma niewystarczającą rozdzielczość dla krótkiego scenariusza MSVC; przyszły benchmark powinien wykonać więcej iteracji z wstrzykniętym zegarem o wyższej rozdzielczości przed ustaleniem progów regresji.
