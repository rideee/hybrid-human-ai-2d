/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/asset_pack.h"
#include "engine/save.h"

#include <stdio.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "CHECK FAILED: %s (%d)\n", #c, __LINE__); return 1; } } while (0)

static int mutate(const char *path, long offset, int value)
{
    FILE *f = fopen(path, "r+b");
    if (f == NULL) return 0;
    if (fseek(f, offset, SEEK_SET) != 0 || fputc(value, f) == EOF) { fclose(f); return 0; }
    return fclose(f) == 0;
}

static int restore(const char *path, const unsigned char *data, size_t size)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) return 0;
    if (fwrite(data, 1u, size, f) != size) { fclose(f); return 0; }
    return fclose(f) == 0;
}

int main(void)
{
    Arena arena, registry_arena;
    AssetPackInput inputs[4], bad[2];
    AssetPack pack;
    AssetPackEntry found;
    AssetRegistry registry;
    AssetHandle texture, shared, audio, tileset, json;
    unsigned char original[4096];
    const char *path = "test_assets.hha";
    size_t size, file_size;
    CHECK(arena_init(&arena, 16384u) == ENGINE_STATUS_OK);
    CHECK(arena_init(&registry_arena, 16384u) == ENGINE_STATUS_OK);
    memset(inputs, 0, sizeof(inputs));
    inputs[0].type = ASSET_TYPE_JSON; inputs[0].logical_path = "maps/demo.json";
    inputs[0].data = "{}"; inputs[0].size = 2u;
    inputs[1].type = ASSET_TYPE_TEXTURE; inputs[1].logical_path = "sprites/player.bin";
    inputs[1].data = "pixels"; inputs[1].size = 6u;
    inputs[2].type = ASSET_TYPE_AUDIO; inputs[2].logical_path = "audio/gate.pcm";
    inputs[2].data = "123456789"; inputs[2].size = 9u;
    inputs[3].type = ASSET_TYPE_TILESET; inputs[3].logical_path = "tiles/main.bin";
    CHECK(asset_pack_write_file(path, inputs, 4u) == ENGINE_STATUS_OK);
    {
        FILE *f = fopen(path, "rb"); long length;
        CHECK(f != NULL && fseek(f, 0L, SEEK_END) == 0 && (length = ftell(f)) > 0L && length <= (long)sizeof(original));
        file_size = (size_t)length;
        CHECK(fseek(f, 0L, SEEK_SET) == 0 && fread(original, 1u, file_size, f) == file_size && fclose(f) == 0);
    }
    CHECK(asset_pack_write_file("test_assets_2.hha", inputs, 4u) == ENGINE_STATUS_OK);
    {
        FILE *a = fopen(path, "rb"), *b = fopen("test_assets_2.hha", "rb");
        int ca, cb;
        CHECK(a != NULL && b != NULL);
        do { ca = fgetc(a); cb = fgetc(b); CHECK(ca == cb); } while (ca != EOF);
        fclose(a); fclose(b);
    }
    CHECK(asset_pack_load(path, &arena, &pack) == ENGINE_STATUS_OK && pack.entry_count == 4u);
    CHECK(asset_pack_find(&pack, ASSET_TYPE_AUDIO, "audio/gate.pcm", &found) != NULL);
    CHECK(found.size == 9u && found.crc32 == 0xCBF43926u);
    CHECK(asset_pack_find(&pack, ASSET_TYPE_TEXTURE, "audio/gate.pcm", &found) == NULL);
    CHECK(asset_registry_init(&registry, &registry_arena, 8u) == ENGINE_STATUS_OK);
    texture = asset_acquire_packed(&registry, &pack, ASSET_TYPE_TEXTURE, "sprites/player.bin");
    shared = asset_acquire_packed(&registry, &pack, ASSET_TYPE_TEXTURE, "sprites/player.bin");
    audio = asset_acquire_packed(&registry, &pack, ASSET_TYPE_AUDIO, "audio/gate.pcm");
    tileset = asset_acquire_packed(&registry, &pack, ASSET_TYPE_TILESET, "tiles/main.bin");
    json = asset_acquire_packed(&registry, &pack, ASSET_TYPE_JSON, "maps/demo.json");
    CHECK(texture != 0u && shared == texture && asset_reference_count(&registry, texture) == 2u);
    CHECK(audio != 0u && tileset != 0u && json != 0u);
    CHECK(strcmp((const char *)asset_data(&registry, json, &size), "{}") == 0 && size == 2u);
    CHECK(asset_acquire_packed(&registry, &pack, ASSET_TYPE_JSON, "../secret") == 0u);
    CHECK(asset_hot_reload(&registry, 1) == ENGINE_STATUS_OK); /* Packed entries are never replaced from disk. */
    CHECK(asset_release_scene(&registry) == ENGINE_STATUS_OK || !asset_handle_valid(&registry, texture));

    bad[0] = inputs[0]; bad[1] = inputs[0];
    CHECK(asset_pack_write_file("bad.hha", bad, 2u) == ENGINE_STATUS_INVALID_ARGUMENT);
    bad[1] = inputs[1]; bad[1].logical_path = "../secret";
    CHECK(asset_pack_write_file("bad.hha", bad, 2u) == ENGINE_STATUS_INVALID_ARGUMENT);
    bad[1].logical_path = "/absolute";
    CHECK(asset_pack_write_file("bad.hha", bad, 2u) == ENGINE_STATUS_INVALID_ARGUMENT);
    bad[1].logical_path = "a//b";
    CHECK(asset_pack_write_file("bad.hha", bad, 2u) == ENGINE_STATUS_INVALID_ARGUMENT);

    CHECK(mutate(path, 8, 9));
    arena_reset(&arena);
    CHECK(asset_pack_load(path, &arena, &pack) == ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(restore(path, original, file_size));
    CHECK(mutate(path, (long)file_size - 1L, 'X'));
    arena_reset(&arena);
    CHECK(asset_pack_load(path, &arena, &pack) == ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(restore(path, original, file_size));
    original[file_size - 1u] = 0u;
    CHECK(restore(path, original, file_size - 1u));
    arena_reset(&arena);
    CHECK(asset_pack_load(path, &arena, &pack) == ENGINE_STATUS_VALIDATION_ERROR);
    remove(path); remove("test_assets_2.hha"); remove("bad.hha");
    arena_free(&registry_arena); arena_free(&arena);
    puts("Asset pack headless tests passed.");
    return 0;
}
