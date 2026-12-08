# Data formats

**Polski:** [DATA_FORMATS.pl.md](DATA_FORMATS.pl.md)

## Asset archive `HHA2PAK1`, version 1

All integers are little-endian. The 16-byte header is 8-byte magic `HHA2PAK1`, `uint32 version`, and `uint32 entry_count`. Each table record contains `uint32 type`, `uint32 path_length`, `uint64 data_size`, `uint64 data_offset`, `uint32 crc32`, followed by exactly `path_length` UTF-8 path bytes without NUL. Payload bytes follow the table.

Paths are relative, use `/`, and reject empty components, `.`, `..`, backslashes, drive separators, control bytes, and absolute paths. The `(path,type)` key is unique. Writer output is sorted lexicographically by path and then numeric type, making identical inputs byte-identical. CRC32 uses the same polynomial as Save/Load. The reader rejects bad magic/version, invalid types and paths, truncation, out-of-range offsets, and CRC mismatch. Maximum archive size is 256 MiB and maximum entry count is 4096.

Manifest lines are `type|logical/path|source/path`; empty lines and lines beginning with `#` are ignored.

## Core map JSON

The simplified `tilemap_load_json` input contains positive `width`, `height`, `chunk_size`, `start`/`exit` points, and `tiles`. The row-major array has exactly `width * height` numeric IDs: 0 empty, 1 solid, 2 one-way, 3/4 slopes, 5 sight blocker, 6 water, 7 hazard. The full editor map schema is a separate, versioned five-layer format documented with `editor_map_write_json`.

## Save `HHA2SAV1`

The 24-byte header contains magic, header size, schema version, payload size, and CRC32. Only dynamic state is stored. Atomic replacement uses a `.tmp` file; migration steps are explicit and sequential.
