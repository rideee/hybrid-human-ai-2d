/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/assets.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define ASSET_INDEX_SHIFT 0u
#define ASSET_GENERATION_SHIFT 12u
#define ASSET_TYPE_SHIFT 24u

static AssetEntry *asset_find_entry(const AssetRegistry *registry, AssetHandle handle)
{
    uint32_t index = asset_handle_index(handle);
    AssetEntry *entry;
    if (registry == NULL || handle == ASSET_INVALID_HANDLE || index >= registry->capacity ||
        asset_handle_type(handle) == 0 || asset_handle_generation(handle) == 0) {
        return NULL;
    }
    entry = &registry->entries[index];
    if (entry->references == 0u || entry->generation != asset_handle_generation(handle) ||
        entry->type != asset_handle_type(handle)) {
        return NULL;
    }
    return entry;
}

static int64_t asset_modified_time(const char *path)
{
    struct stat info;
    return stat(path, &info) == 0 ? (int64_t)info.st_mtime : 0;
}

static EngineStatus asset_load_entry(AssetRegistry *registry, AssetEntry *entry)
{
    FILE *file;
    long length;
    void *data;
    size_t read_count;
    file = fopen(entry->path, "rb");
    if (file == NULL) return ENGINE_STATUS_FAILURE;
    if (fseek(file, 0L, SEEK_END) != 0) {
        fclose(file);
        return ENGINE_STATUS_FAILURE;
    }
    length = ftell(file);
    if (length < 0L || fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return ENGINE_STATUS_FAILURE;
    }
    data = arena_alloc(registry->arena, (size_t)length + 1u, _Alignof(long double));
    if (data == NULL) {
        fclose(file);
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    read_count = length > 0L ? fread(data, 1u, (size_t)length, file) : 0u;
    fclose(file);
    if (read_count != (size_t)length) return ENGINE_STATUS_FAILURE;
    ((unsigned char *)data)[length] = 0u;
    entry->data = data;
    entry->size = (size_t)length;
    entry->modified_time = asset_modified_time(entry->path);
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL asset_registry_init(AssetRegistry *registry,
                                             Arena *arena,
                                             uint32_t capacity)
{
    if (registry == NULL || arena == NULL || capacity == 0u || capacity > ASSET_INDEX_MASK) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(registry, 0, sizeof(*registry));
    registry->entries = (AssetEntry *)arena_alloc(arena,
                                                 (size_t)capacity * sizeof(AssetEntry),
                                                 _Alignof(AssetEntry));
    if (registry->entries == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memset(registry->entries, 0, (size_t)capacity * sizeof(AssetEntry));
    registry->arena = arena;
    registry->capacity = capacity;
    return ENGINE_STATUS_OK;
}

AssetHandle ENGINE_CALL asset_acquire(AssetRegistry *registry,
                                      AssetType type,
                                      const char *path)
{
    uint32_t i;
    AssetEntry *free_entry = NULL;
    uint32_t free_index = 0u;
    if (registry == NULL || path == NULL || path[0] == '\0' ||
        strlen(path) >= ASSET_PATH_CAPACITY || type < ASSET_TYPE_TEXTURE ||
        type > ASSET_TYPE_JSON) {
        return ASSET_INVALID_HANDLE;
    }
    for (i = 0u; i < registry->capacity; ++i) {
        AssetEntry *entry = &registry->entries[i];
        if (entry->references > 0u && entry->type == type &&
            strcmp(entry->path, path) == 0) {
            if (entry->references == UINT16_MAX) return ASSET_INVALID_HANDLE;
            entry->references += 1u;
            return (uint32_t)type << ASSET_TYPE_SHIFT |
                   (uint32_t)entry->generation << ASSET_GENERATION_SHIFT |
                   i << ASSET_INDEX_SHIFT;
        }
        if (entry->references == 0u && free_entry == NULL) {
            free_entry = entry;
            free_index = i;
        }
    }
    if (free_entry == NULL) return ASSET_INVALID_HANDLE;
    {
        uint16_t generation = free_entry->generation;
        memset(free_entry, 0, sizeof(*free_entry));
        free_entry->generation = generation == 0u ? 1u : generation;
    }
    free_entry->type = type;
    free_entry->references = 1u;
    strcpy(free_entry->path, path);
    if (asset_load_entry(registry, free_entry) != ENGINE_STATUS_OK) {
        free_entry->references = 0u;
        free_entry->generation = 0u;
        free_entry->path[0] = '\0';
        return ASSET_INVALID_HANDLE;
    }
    return (uint32_t)type << ASSET_TYPE_SHIFT |
           (uint32_t)free_entry->generation << ASSET_GENERATION_SHIFT |
           free_index << ASSET_INDEX_SHIFT;
}

EngineStatus ENGINE_CALL asset_release(AssetRegistry *registry, AssetHandle handle)
{
    AssetEntry *entry = asset_find_entry(registry, handle);
    if (entry == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    entry->references -= 1u;
    if (entry->references == 0u) {
        entry->generation = (uint16_t)((entry->generation + 1u) & ASSET_GENERATION_MASK);
        if (entry->generation == 0u) entry->generation = 1u;
        entry->data = NULL;
        entry->size = 0u;
        entry->modified_time = 0;
        entry->path[0] = '\0';
    }
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL asset_release_scene(AssetRegistry *registry)
{
    uint32_t i;
    if (registry == NULL) return;
    for (i = 0u; i < registry->capacity; ++i) {
        AssetEntry *entry = &registry->entries[i];
        if (entry->references > 0u) {
            entry->references = 1u;
            entry->type = (AssetType)asset_handle_type(
                (uint32_t)entry->type << ASSET_TYPE_SHIFT |
                (uint32_t)entry->generation << ASSET_GENERATION_SHIFT | i);
            asset_release(registry, (uint32_t)entry->type << ASSET_TYPE_SHIFT |
                                    (uint32_t)entry->generation << ASSET_GENERATION_SHIFT | i);
        }
    }
}

int ENGINE_CALL asset_handle_valid(const AssetRegistry *registry, AssetHandle handle)
{
    return asset_find_entry(registry, handle) != NULL;
}

const void *ENGINE_CALL asset_data(const AssetRegistry *registry,
                                   AssetHandle handle,
                                   size_t *size)
{
    AssetEntry *entry = asset_find_entry(registry, handle);
    if (size != NULL) *size = entry != NULL ? entry->size : 0u;
    return entry != NULL ? entry->data : NULL;
}

uint32_t ENGINE_CALL asset_reference_count(const AssetRegistry *registry,
                                           AssetHandle handle)
{
    AssetEntry *entry = asset_find_entry(registry, handle);
    return entry != NULL ? entry->references : 0u;
}

EngineStatus ENGINE_CALL asset_hot_reload(AssetRegistry *registry, int force_all)
{
#if defined(DEVELOPER) && DEVELOPER == 1
    uint32_t i;
    if (registry == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    for (i = 0u; i < registry->capacity; ++i) {
        AssetEntry *entry = &registry->entries[i];
        if (entry->references > 0u && entry->packed == 0u &&
            (force_all != 0 || asset_modified_time(entry->path) > entry->modified_time)) {
            EngineStatus status = asset_load_entry(registry, entry);
            if (status != ENGINE_STATUS_OK) return status;
        }
    }
    return ENGINE_STATUS_OK;
#else
    (void)registry;
    (void)force_all;
    return ENGINE_STATUS_INVALID_STATE;
#endif
}

AssetType ENGINE_CALL asset_handle_type(AssetHandle handle)
{
    return (AssetType)(handle >> ASSET_TYPE_SHIFT);
}

uint32_t ENGINE_CALL asset_handle_index(AssetHandle handle)
{
    return (handle >> ASSET_INDEX_SHIFT) & ASSET_INDEX_MASK;
}

uint32_t ENGINE_CALL asset_handle_generation(AssetHandle handle)
{
    return (handle >> ASSET_GENERATION_SHIFT) & ASSET_GENERATION_MASK;
}
