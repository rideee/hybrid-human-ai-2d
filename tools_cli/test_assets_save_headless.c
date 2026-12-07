/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/assets.h"
#include "engine/save.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "CHECK FAILED: %s (%s:%d)\n",                   \
                    #condition, __FILE__, __LINE__);                           \
            return 1;                                                          \
        }                                                                      \
    } while (0)

typedef struct DynamicState {
    int32_t player_x;
    uint32_t flags;
} DynamicState;

typedef struct StaticMap {
    uint32_t width;
    uint32_t height;
} StaticMap;

static int write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL) return 0;
    if (fwrite(text, 1u, strlen(text), file) != strlen(text)) {
        fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

static EngineStatus migrate_v1_v2(Arena *arena,
                                  const void *input,
                                  size_t input_size,
                                  void **output,
                                  size_t *output_size)
{
    DynamicState *state;
    if (input_size != sizeof(int32_t)) return ENGINE_STATUS_VALIDATION_ERROR;
    state = (DynamicState *)arena_alloc(arena, sizeof(DynamicState), _Alignof(DynamicState));
    if (state == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memcpy(&state->player_x, input, sizeof(int32_t));
    state->flags = 42u;
    *output = state;
    *output_size = sizeof(*state);
    return ENGINE_STATUS_OK;
}

static int test_assets(void)
{
    Arena arena;
    AssetRegistry registry;
    AssetHandle first;
    AssetHandle shared;
    AssetHandle other;
    AssetHandle reacquired;
    size_t size;
    const char *path = "test_asset_runtime.txt";
    CHECK(write_text(path, "old"));
    CHECK(arena_init(&arena, 131072u) == ENGINE_STATUS_OK);
    CHECK(asset_registry_init(&registry, &arena, 8u) == ENGINE_STATUS_OK);
    first = asset_acquire(&registry, ASSET_TYPE_TEXTURE, path);
    CHECK(first != ASSET_INVALID_HANDLE);
    shared = asset_acquire(&registry, ASSET_TYPE_TEXTURE, path);
    CHECK(shared == first && asset_reference_count(&registry, first) == 2u);
    CHECK(asset_release(&registry, shared) == ENGINE_STATUS_OK);
    CHECK(asset_handle_valid(&registry, first));
    CHECK(strcmp((const char *)asset_data(&registry, first, &size), "old") == 0 && size == 3u);
    CHECK(write_text(path, "new-content"));
    CHECK(asset_hot_reload(&registry, 1) == ENGINE_STATUS_OK);
    CHECK(strcmp((const char *)asset_data(&registry, first, &size), "new-content") == 0);
    CHECK(size == 11u && asset_handle_valid(&registry, first));
    other = asset_acquire(&registry, ASSET_TYPE_JSON, path);
    CHECK(other != ASSET_INVALID_HANDLE && asset_handle_type(other) == ASSET_TYPE_JSON);
    CHECK(asset_release(&registry, other) == ENGINE_STATUS_OK);
    CHECK(asset_release(&registry, first) == ENGINE_STATUS_OK);
    CHECK(!asset_handle_valid(&registry, first));
    CHECK(asset_data(&registry, first, &size) == NULL && size == 0u);
    CHECK(asset_release(&registry, first) == ENGINE_STATUS_INVALID_ARGUMENT);
    reacquired = asset_acquire(&registry, ASSET_TYPE_TEXTURE, path);
    CHECK(reacquired != ASSET_INVALID_HANDLE && reacquired != first);
    CHECK(!asset_handle_valid(&registry, first));
    asset_release_scene(&registry);
    CHECK(!asset_handle_valid(&registry, reacquired));
    remove(path);
    arena_free(&arena);
    return 0;
}

static int test_save_load_and_corruption(void)
{
    Arena arena;
    DynamicState dynamic;
    DynamicState restored;
    StaticMap map;
    SaveData save;
    SaveData loaded;
    const char *path = "test_dynamic_state.sav";
    FILE *file;
    CHECK(arena_init(&arena, 131072u) == ENGINE_STATUS_OK);
    dynamic.player_x = 125;
    dynamic.flags = 9u;
    map.width = 64u;
    map.height = 32u;
    save.schema_version = 2u;
    save.data = &dynamic;
    save.size = sizeof(dynamic);
    CHECK(save_write_file(path, &save) == ENGINE_STATUS_OK);
    dynamic.player_x = -500;
    dynamic.flags = 0u;
    CHECK(save_read_file(path, 2u, NULL, 0u, &arena, &loaded) == ENGINE_STATUS_OK);
    CHECK(loaded.schema_version == 2u && loaded.size == sizeof(restored));
    memcpy(&restored, loaded.data, sizeof(restored));
    CHECK(restored.player_x == 125 && restored.flags == 9u);
    CHECK(map.width == 64u && map.height == 32u);

    file = fopen(path, "r+b");
    CHECK(file != NULL);
    CHECK(fseek(file, 24L, SEEK_SET) == 0);
    CHECK(fputc(99, file) != EOF);
    CHECK(fclose(file) == 0);
    CHECK(save_read_file(path, 2u, NULL, 0u, &arena, &loaded) ==
          ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(save_read_file(path, 3u, NULL, 0u, &arena, &loaded) ==
          ENGINE_STATUS_VALIDATION_ERROR);
    remove(path);
    arena_free(&arena);
    return 0;
}

static int test_migration(void)
{
    Arena arena;
    SaveData save;
    SaveData loaded;
    SaveMigrationStep step;
    DynamicState restored;
    int32_t old_position = 77;
    const char *path = "test_migration.sav";
    CHECK(arena_init(&arena, 65536u) == ENGINE_STATUS_OK);
    save.schema_version = 1u;
    save.data = &old_position;
    save.size = sizeof(old_position);
    CHECK(save_write_file(path, &save) == ENGINE_STATUS_OK);
    step.from_version = 1u;
    step.migrate = migrate_v1_v2;
    CHECK(save_read_file(path, 2u, &step, 1u, &arena, &loaded) == ENGINE_STATUS_OK);
    CHECK(loaded.schema_version == 2u && loaded.size == sizeof(restored));
    memcpy(&restored, loaded.data, sizeof(restored));
    CHECK(restored.player_x == 77 && restored.flags == 42u);
    CHECK(save_crc32("123456789", 9u) == 0xCBF43926u);
    remove(path);
    arena_free(&arena);
    return 0;
}

int main(void)
{
    CHECK(test_assets() == 0);
    CHECK(test_save_load_and_corruption() == 0);
    CHECK(test_migration() == 0);
    puts("Assets and Save/Load headless tests passed.");
    return 0;
}
