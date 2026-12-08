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


## Full editor map JSON, schema 1

`editor_map_write_json` writes `schema_version:1`, `width`, `height`, `chunk_size`, and `layers`. Layers are `ground`, `props`, `collision_navigation`, `triggers`, and `overhead`; each is a row-major array of exactly `width * height` objects containing `id` and `mask`. `autotile4`/`autotile8` are derived during load rather than persisted. The reader strictly validates object shape, counts, ranges, and schema version.

## Editor project JSON, schema 1

`editor_project_write_json` reflects `EditorProjectData`: `entity`, `overlays`, `schema_version`, `selection_type`, `tile_layer`, `tile_x`, and `tile_y`. Selection types are 0 none, 1 entity, 2 tile. Overlay bits are grid=1, hitboxes=2, AI paths=4, trigger zones=8, light bounds=16. This is editor view state, not the game save.

## trigger_switch JSON, schema 1

The root contains `relations` and `schema_version`. Each relation contains `flag_index` (0–255), `gate`, `id`, `inverted` (0/1), `kind` (0 lever, 1 pressure plate), and `source`. IDs are unique and stable; `next_id` is reconstructed above the maximum loaded ID. Optional ECS validation requires live source/gate entities. Array order is stable and duplicate IDs are rejected.

## Reflected struct JSON

`json_write_struct` writes only descriptor-declared fields with recursively alphabetized object keys. `json_read_struct` requires every field and rejects unknown fields. Supported field types are INT, FLOAT, BOOL, STRING, VEC2, COLOR, and ENUM. String and numeric limits come from descriptors. Callers own output buffers and instances.
