/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_SAVE_H
#define ENGINE_SAVE_H

#include "engine/arena.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

#define SAVE_SCHEMA_VERSION 1u

typedef EngineStatus (*SaveMigration)(Arena *arena,
                                      const void *input,
                                      size_t input_size,
                                      void **output,
                                      size_t *output_size);

typedef struct SaveMigrationStep {
    uint32_t from_version;
    SaveMigration migrate;
} SaveMigrationStep;

typedef struct SaveData {
    uint32_t schema_version;
    const void *data;
    size_t size;
} SaveData;

uint32_t ENGINE_CALL save_crc32(const void *data, size_t size);
/* Writes only dynamic payload; static map definitions are intentionally excluded. */
EngineStatus ENGINE_CALL save_write_file(const char *path, const SaveData *save);
EngineStatus ENGINE_CALL save_read_file(const char *path,
                                       uint32_t target_version,
                                       const SaveMigrationStep *migrations,
                                       size_t migration_count,
                                       Arena *arena,
                                       SaveData *save);

#endif /* ENGINE_SAVE_H */
