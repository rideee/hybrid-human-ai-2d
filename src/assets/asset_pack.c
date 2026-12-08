/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/asset_pack.h"
#include "engine/save.h"

#include <stdio.h>
#include <string.h>

#define PACK_HEADER_SIZE 16u
#define PACK_ENTRY_FIXED_SIZE 28u

static void put32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24);
}

static void put64(unsigned char *p, uint64_t v)
{
    put32(p, (uint32_t)v); put32(p + 4, (uint32_t)(v >> 32));
}

static uint32_t get32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static uint64_t get64(const unsigned char *p)
{
    return (uint64_t)get32(p) | (uint64_t)get32(p + 4) << 32;
}

static int valid_type(AssetType type)
{
    return type >= ASSET_TYPE_TEXTURE && type <= ASSET_TYPE_JSON;
}

static int valid_path(const char *path, size_t length)
{
    size_t i;
    if (path == NULL || length == 0u || length >= ASSET_PATH_CAPACITY || path[0] == '/' ||
        path[length] != '\0' || path[length - 1u] == '/') return 0;
    for (i = 0u; i < length; ++i) {
        if (path[i] == '\0' || path[i] == '\\' || path[i] == ':' ||
            (unsigned char)path[i] < 32u || (i > 0u && path[i] == '/' && path[i - 1u] == '/')) return 0;
        if ((i == 0u || path[i - 1u] == '/') && path[i] == '.' &&
            (i + 1u == length || path[i + 1u] == '/' ||
             (path[i + 1u] == '.' && (i + 2u == length || path[i + 2u] == '/')))) return 0;
    }
    return 1;
}

static int input_before(const AssetPackInput *a, const AssetPackInput *b)
{
    int path_order = strcmp(a->logical_path, b->logical_path);
    return path_order < 0 || (path_order == 0 && a->type < b->type);
}

static uint32_t input_for_rank(const AssetPackInput *inputs, uint32_t count, uint32_t wanted)
{
    uint32_t j;
    for (j = 0u; j < count; ++j) {
        uint32_t k, rank = 0u;
        for (k = 0u; k < count; ++k) if (input_before(&inputs[k], &inputs[j])) ++rank;
        if (rank == wanted) return j;
    }
    return UINT32_MAX;
}

EngineStatus ENGINE_CALL asset_pack_write_file(const char *path,
                                               const AssetPackInput *inputs,
                                               uint32_t count)
{
    uint32_t i;
    uint64_t offset = PACK_HEADER_SIZE;
    FILE *file;
    unsigned char header[PACK_HEADER_SIZE];
    if (path == NULL || path[0] == '\0' || (inputs == NULL && count != 0u) ||
        count == 0u || count > ASSET_PACK_MAX_ENTRIES) return ENGINE_STATUS_INVALID_ARGUMENT;
    for (i = 0u; i < count; ++i) {
        if (!valid_type(inputs[i].type) || !valid_path(inputs[i].logical_path, strlen(inputs[i].logical_path)) ||
            (inputs[i].data == NULL && inputs[i].size != 0u) ||
            inputs[i].size > ASSET_PACK_MAX_FILE_SIZE) return ENGINE_STATUS_INVALID_ARGUMENT;
        offset += PACK_ENTRY_FIXED_SIZE + strlen(inputs[i].logical_path);
    }
    if (offset > ASSET_PACK_MAX_FILE_SIZE) return ENGINE_STATUS_INVALID_ARGUMENT;
    for (i = 0u; i < count; ++i) {
        uint32_t j;
        for (j = i + 1u; j < count; ++j) {
            if (inputs[i].type == inputs[j].type && strcmp(inputs[i].logical_path, inputs[j].logical_path) == 0)
                return ENGINE_STATUS_INVALID_ARGUMENT;
        }
    }
    file = fopen(path, "wb");
    if (file == NULL) return ENGINE_STATUS_FAILURE;
    memcpy(header, "HHA2PAK1", 8u); put32(header + 8, ASSET_PACK_VERSION); put32(header + 12, count);
    if (fwrite(header, 1u, sizeof(header), file) != sizeof(header)) { fclose(file); return ENGINE_STATUS_FAILURE; }
    offset = PACK_HEADER_SIZE;
    for (i = 0u; i < count; ++i) offset += PACK_ENTRY_FIXED_SIZE + strlen(inputs[i].logical_path);
    for (i = 0u; i < count; ++i) {
        uint32_t selected = input_for_rank(inputs, count, i);
        unsigned char fixed[PACK_ENTRY_FIXED_SIZE];
        size_t length = strlen(inputs[selected].logical_path);
        put32(fixed, (uint32_t)inputs[selected].type); put32(fixed + 4, (uint32_t)length);
        put64(fixed + 8, inputs[selected].size); put64(fixed + 16, offset);
        put32(fixed + 24, save_crc32(inputs[selected].data, inputs[selected].size));
        if (fwrite(fixed, 1u, sizeof(fixed), file) != sizeof(fixed) ||
            fwrite(inputs[selected].logical_path, 1u, length, file) != length) { fclose(file); return ENGINE_STATUS_FAILURE; }
        offset += inputs[selected].size;
    }
    offset = PACK_HEADER_SIZE;
    for (i = 0u; i < count; ++i) offset += PACK_ENTRY_FIXED_SIZE + strlen(inputs[i].logical_path);
    for (i = 0u; i < count; ++i) {
        uint32_t selected = input_for_rank(inputs, count, i);
        if (inputs[selected].size != 0u && fwrite(inputs[selected].data, 1u, inputs[selected].size, file) != inputs[selected].size) {
            fclose(file); return ENGINE_STATUS_FAILURE;
        }
    }
    if (fflush(file) != 0 || fclose(file) != 0) { remove(path); return ENGINE_STATUS_FAILURE; }
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL asset_pack_load(const char *path, Arena *arena, AssetPack *pack)
{
    FILE *file;
    long length;
    unsigned char *data;
    uint32_t count, i;
    size_t cursor = PACK_HEADER_SIZE;
    if (path == NULL || arena == NULL || pack == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    memset(pack, 0, sizeof(*pack));
    file = fopen(path, "rb");
    if (file == NULL) return ENGINE_STATUS_FAILURE;
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) < 0L || fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file); return ENGINE_STATUS_FAILURE;
    }
    if (length < (long)PACK_HEADER_SIZE || (uint64_t)length > ASSET_PACK_MAX_FILE_SIZE) {
        fclose(file); return ENGINE_STATUS_VALIDATION_ERROR;
    }
    data = (unsigned char *)arena_alloc(arena, (size_t)length, _Alignof(uint64_t));
    if (data == NULL) { fclose(file); return ENGINE_STATUS_OUT_OF_MEMORY; }
    if (fread(data, 1u, (size_t)length, file) != (size_t)length || fclose(file) != 0) return ENGINE_STATUS_FAILURE;
    if (memcmp(data, "HHA2PAK1", 8u) != 0 || get32(data + 8) != ASSET_PACK_VERSION) return ENGINE_STATUS_VALIDATION_ERROR;
    count = get32(data + 12);
    if (count == 0u || count > ASSET_PACK_MAX_ENTRIES) return ENGINE_STATUS_VALIDATION_ERROR;
    for (i = 0u; i < count; ++i) {
        const unsigned char *fixed;
        uint32_t path_length;
        uint64_t data_size, data_offset;
        if (cursor > (size_t)length || (size_t)length - cursor < PACK_ENTRY_FIXED_SIZE) return ENGINE_STATUS_VALIDATION_ERROR;
        fixed = data + cursor;
        path_length = get32(fixed + 4);
        if (!valid_type((AssetType)get32(fixed)) || cursor + PACK_ENTRY_FIXED_SIZE > (size_t)length ||
            (size_t)length - cursor - PACK_ENTRY_FIXED_SIZE < path_length) return ENGINE_STATUS_VALIDATION_ERROR;
        data_size = get64(fixed + 8); data_offset = get64(fixed + 16);
        if (data_offset > (uint64_t)length || data_size > (uint64_t)length - data_offset) return ENGINE_STATUS_VALIDATION_ERROR;
        cursor += PACK_ENTRY_FIXED_SIZE;
        {
            char path_buffer[ASSET_PATH_CAPACITY];
            if (path_length >= sizeof(path_buffer)) return ENGINE_STATUS_VALIDATION_ERROR;
            memcpy(path_buffer, data + cursor, path_length); path_buffer[path_length] = '\0';
            if (!valid_path(path_buffer, path_length)) return ENGINE_STATUS_VALIDATION_ERROR;
        }
        if (save_crc32(data + (size_t)data_offset, (size_t)data_size) != get32(fixed + 24)) return ENGINE_STATUS_VALIDATION_ERROR;
        cursor += path_length;
    }
    if (cursor > (size_t)length) return ENGINE_STATUS_VALIDATION_ERROR;
    pack->file_data = data; pack->file_size = (size_t)length; pack->entry_count = count; pack->table = data + PACK_HEADER_SIZE;
    return ENGINE_STATUS_OK;
}

const AssetPackEntry *ENGINE_CALL asset_pack_find(const AssetPack *pack,
                                                  AssetType type,
                                                  const char *logical_path,
                                                  AssetPackEntry *entry)
{
    uint32_t i;
    size_t cursor = 0u, length;
    if (pack == NULL || entry == NULL || logical_path == NULL || !valid_type(type)) return NULL;
    length = strlen(logical_path);
    if (!valid_path(logical_path, length)) return NULL;
    for (i = 0u; i < pack->entry_count; ++i) {
        const unsigned char *fixed = pack->table + cursor;
        uint32_t path_length = get32(fixed + 4);
        cursor += PACK_ENTRY_FIXED_SIZE;
        if ((AssetType)get32(fixed) == type && path_length == length &&
            memcmp(pack->table + cursor, logical_path, length) == 0) {
            entry->type = type; entry->path = (const char *)pack->table + cursor;
            entry->data = pack->file_data + (size_t)get64(fixed + 16); entry->size = (size_t)get64(fixed + 8);
            entry->crc32 = get32(fixed + 24); return entry;
        }
        cursor += path_length;
    }
    return NULL;
}

AssetHandle ENGINE_CALL asset_acquire_packed(AssetRegistry *registry,
                                             const AssetPack *pack,
                                             AssetType type,
                                             const char *logical_path)
{
    AssetPackEntry packed;
    uint32_t i, free_index = UINT32_MAX;
    void *copy;
    if (registry == NULL || asset_pack_find(pack, type, logical_path, &packed) == NULL) return ASSET_INVALID_HANDLE;
    for (i = 0u; i < registry->capacity; ++i) {
        AssetEntry *e = &registry->entries[i];
        if (e->references != 0u && e->type == type && strcmp(e->path, logical_path) == 0) {
            uint16_t generation;
            if (!e->packed || e->references == UINT16_MAX) return ASSET_INVALID_HANDLE;
            ++e->references; generation = e->generation;
            return (uint32_t)type << 24 | (uint32_t)generation << 12 | i;
        }
        if (e->references == 0u && free_index == UINT32_MAX) free_index = i;
    }
    if (free_index == UINT32_MAX) return ASSET_INVALID_HANDLE;
    copy = arena_alloc(registry->arena, packed.size + 1u, _Alignof(long double));
    if (copy == NULL) return ASSET_INVALID_HANDLE;
    memcpy(copy, packed.data, packed.size); ((unsigned char *)copy)[packed.size] = 0u;
    {
        AssetEntry *e = &registry->entries[free_index];
        uint16_t generation = e->generation == 0u ? 1u : e->generation;
        memset(e, 0, sizeof(*e));
        e->type = type; e->generation = generation; e->references = 1u; e->data = copy;
        e->size = packed.size; e->packed = 1u; strcpy(e->path, logical_path);
        return (uint32_t)type << 24 | (uint32_t)generation << 12 | free_index;
    }
}
