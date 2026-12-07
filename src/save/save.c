/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/save.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define SAVE_HEADER_SIZE 24u
#define SAVE_MAX_PAYLOAD (64u * 1024u * 1024u)

static void save_u32(unsigned char *output, uint32_t value)
{
    output[0] = (unsigned char)(value & 0xFFu);
    output[1] = (unsigned char)((value >> 8) & 0xFFu);
    output[2] = (unsigned char)((value >> 16) & 0xFFu);
    output[3] = (unsigned char)((value >> 24) & 0xFFu);
}

static uint32_t save_read_u32(const unsigned char *input)
{
    return (uint32_t)input[0] | (uint32_t)input[1] << 8 |
           (uint32_t)input[2] << 16 | (uint32_t)input[3] << 24;
}

uint32_t ENGINE_CALL save_crc32(const void *data, size_t size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    uint32_t crc = UINT32_MAX;
    size_t i;
    if (data == NULL && size > 0u) return 0u;
    for (i = 0u; i < size; ++i) {
        uint32_t bit;
        crc ^= bytes[i];
        for (bit = 0u; bit < 8u; ++bit) {
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)-(int32_t)(crc & 1u));
        }
    }
    return ~crc;
}

static EngineStatus save_replace_file(const char *temporary, const char *path)
{
#ifdef _WIN32
    return MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)
               ? ENGINE_STATUS_OK
               : ENGINE_STATUS_FAILURE;
#else
    return rename(temporary, path) == 0 ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
#endif
}

EngineStatus ENGINE_CALL save_write_file(const char *path, const SaveData *save)
{
    unsigned char header[SAVE_HEADER_SIZE];
    char temporary[1024];
    size_t path_length;
    FILE *file;
    EngineStatus result = ENGINE_STATUS_OK;
    if (path == NULL || path[0] == '\0' || save == NULL ||
        save->schema_version == 0u || (save->data == NULL && save->size > 0u) ||
        save->size > SAVE_MAX_PAYLOAD) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    path_length = strlen(path);
    if (path_length + 5u > sizeof(temporary)) return ENGINE_STATUS_INVALID_ARGUMENT;
    memcpy(temporary, path, path_length);
    memcpy(temporary + path_length, ".tmp", 5u);
    memcpy(header, "HHA2SAV1", 8u);
    save_u32(header + 8, SAVE_HEADER_SIZE);
    save_u32(header + 12, save->schema_version);
    save_u32(header + 16, (uint32_t)save->size);
    save_u32(header + 20, save_crc32(save->data, save->size));
    file = fopen(temporary, "wb");
    if (file == NULL) {
        return ENGINE_STATUS_FAILURE;
    }
    if (fwrite(header, 1u, sizeof(header), file) != sizeof(header) ||
        (save->size > 0u && fwrite(save->data, 1u, save->size, file) != save->size) ||
        fflush(file) != 0) {
        result = ENGINE_STATUS_FAILURE;
    }
    if (fclose(file) != 0) result = ENGINE_STATUS_FAILURE;
    if (result == ENGINE_STATUS_OK) result = save_replace_file(temporary, path);
    if (result != ENGINE_STATUS_OK) remove(temporary);
    return result;
}

static const SaveMigrationStep *save_find_migration(const SaveMigrationStep *migrations,
                                                    size_t count,
                                                    uint32_t version)
{
    size_t i;
    for (i = 0u; i < count; ++i) {
        if (migrations[i].from_version == version) return &migrations[i];
    }
    return NULL;
}

EngineStatus ENGINE_CALL save_read_file(const char *path,
                                       uint32_t target_version,
                                       const SaveMigrationStep *migrations,
                                       size_t migration_count,
                                       Arena *arena,
                                       SaveData *save)
{
    FILE *file;
    unsigned char header[SAVE_HEADER_SIZE];
    unsigned char *file_data = NULL;
    void *payload;
    size_t file_size;
    size_t payload_size;
    uint32_t version;
    long length;
    if (path == NULL || arena == NULL || save == NULL || target_version == 0u ||
        (migrations == NULL && migration_count > 0u)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(save, 0, sizeof(*save));
    file = fopen(path, "rb");
    if (file == NULL) return ENGINE_STATUS_FAILURE;
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) < 0L ||
        fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return ENGINE_STATUS_FAILURE;
    }
    file_size = (size_t)length;
    if (file_size < SAVE_HEADER_SIZE || file_size > SAVE_HEADER_SIZE + SAVE_MAX_PAYLOAD) {
        fclose(file);
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    file_data = (unsigned char *)arena_alloc(arena, file_size, _Alignof(max_align_t));
    if (file_data == NULL) {
        fclose(file);
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    if (fread(file_data, 1u, file_size, file) != file_size) {
        fclose(file);
        return ENGINE_STATUS_FAILURE;
    }
    fclose(file);
    if (memcmp(file_data, "HHA2SAV1", 8u) != 0 ||
        save_read_u32(file_data + 8) != SAVE_HEADER_SIZE) {
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    version = save_read_u32(file_data + 12);
    payload_size = save_read_u32(file_data + 16);
    if (version == 0u || payload_size != file_size - SAVE_HEADER_SIZE ||
        save_crc32(file_data + SAVE_HEADER_SIZE, payload_size) !=
            save_read_u32(file_data + 20)) {
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    payload = arena_alloc(arena, payload_size + 1u, _Alignof(max_align_t));
    if (payload == NULL) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    if (payload_size > 0u) memcpy(payload, file_data + SAVE_HEADER_SIZE, payload_size);
    ((unsigned char *)payload)[payload_size] = 0u;
    while (version < target_version) {
        const SaveMigrationStep *step = save_find_migration(migrations, migration_count, version);
        void *migrated = NULL;
        size_t migrated_size = 0u;
        EngineStatus status;
        if (step == NULL || step->migrate == NULL) return ENGINE_STATUS_VALIDATION_ERROR;
        status = step->migrate(arena, payload, payload_size, &migrated, &migrated_size);
        if (status != ENGINE_STATUS_OK || (migrated == NULL && migrated_size > 0u)) {
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        payload = migrated;
        payload_size = migrated_size;
        version += 1u;
    }
    if (version != target_version) return ENGINE_STATUS_VALIDATION_ERROR;
    save->schema_version = version;
    save->data = payload;
    save->size = payload_size;
    return ENGINE_STATUS_OK;
}
