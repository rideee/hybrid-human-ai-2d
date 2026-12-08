/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_ASSETS_H
#define ENGINE_ASSETS_H

#include "engine/arena.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

#define ASSET_INVALID_HANDLE 0u
#define ASSET_PATH_CAPACITY 260u
#define ASSET_INDEX_MASK 0x0FFFu
#define ASSET_GENERATION_MASK 0x0FFFu

typedef enum AssetType {
    ASSET_TYPE_TEXTURE = 1,
    ASSET_TYPE_AUDIO = 2,
    ASSET_TYPE_TILESET = 3,
    ASSET_TYPE_JSON = 4
} AssetType;

typedef uint32_t AssetHandle;

typedef struct AssetEntry {
    AssetType type;
    uint16_t generation;
    uint16_t references;
    void *data;
    size_t size;
    int64_t modified_time;
    uint32_t packed;
    char path[ASSET_PATH_CAPACITY];
} AssetEntry;

typedef struct AssetRegistry {
    Arena *arena;
    uint32_t capacity;
    AssetEntry *entries;
} AssetRegistry;

EngineStatus ENGINE_CALL asset_registry_init(AssetRegistry *registry,
                                             Arena *arena,
                                             uint32_t capacity);
AssetHandle ENGINE_CALL asset_acquire(AssetRegistry *registry,
                                      AssetType type,
                                      const char *path);
EngineStatus ENGINE_CALL asset_release(AssetRegistry *registry, AssetHandle handle);
void ENGINE_CALL asset_release_scene(AssetRegistry *registry);
int ENGINE_CALL asset_handle_valid(const AssetRegistry *registry, AssetHandle handle);
const void *ENGINE_CALL asset_data(const AssetRegistry *registry,
                                   AssetHandle handle,
                                   size_t *size);
uint32_t ENGINE_CALL asset_reference_count(const AssetRegistry *registry,
                                           AssetHandle handle);
/* Reloads active assets whose files changed. force_all also ignores timestamps. */
EngineStatus ENGINE_CALL asset_hot_reload(AssetRegistry *registry, int force_all);

AssetType ENGINE_CALL asset_handle_type(AssetHandle handle);
uint32_t ENGINE_CALL asset_handle_index(AssetHandle handle);
uint32_t ENGINE_CALL asset_handle_generation(AssetHandle handle);

#endif /* ENGINE_ASSETS_H */
