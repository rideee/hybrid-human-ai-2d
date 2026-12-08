/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_ASSET_PACK_H
#define ENGINE_ASSET_PACK_H

#include "engine/assets.h"

#define ASSET_PACK_VERSION 1u
#define ASSET_PACK_MAX_ENTRIES 4096u
#define ASSET_PACK_MAX_FILE_SIZE (256u * 1024u * 1024u)

typedef struct AssetPackInput {
    AssetType type;
    const char *logical_path;
    const void *data;
    size_t size;
} AssetPackInput;

typedef struct AssetPackEntry {
    AssetType type;
    const char *path;
    const unsigned char *data;
    size_t size;
    uint32_t crc32;
} AssetPackEntry;

typedef struct AssetPack {
    const unsigned char *file_data;
    size_t file_size;
    uint32_t entry_count;
    const unsigned char *table;
} AssetPack;

/* Atomically writes deterministic HHA2PAK1 data; inputs need not be sorted. */
EngineStatus ENGINE_CALL asset_pack_write_file(const char *path,
                                               const AssetPackInput *inputs,
                                               uint32_t count);
EngineStatus ENGINE_CALL asset_pack_load(const char *path, Arena *arena, AssetPack *pack);
const AssetPackEntry *ENGINE_CALL asset_pack_find(const AssetPack *pack,
                                                  AssetType type,
                                                  const char *logical_path,
                                                  AssetPackEntry *entry);
/* Packed entries share handles with subsequent packed acquire calls. */
AssetHandle ENGINE_CALL asset_acquire_packed(AssetRegistry *registry,
                                             const AssetPack *pack,
                                             AssetType type,
                                             const char *logical_path);

#endif /* ENGINE_ASSET_PACK_H */
