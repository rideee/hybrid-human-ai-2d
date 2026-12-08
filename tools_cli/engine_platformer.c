/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "platformer.h"

#include "engine/asset_pack.h"
#include "engine/core.h"
#include "engine/camera.h"
#include "engine/raylib_platform.h"
#include "engine/render.h"

#define Vector2 RaylibVector2
#define Color RaylibColor
#define Rectangle RaylibRectangle
#define Camera2D RaylibCamera2D
#include "raylib.h"
#undef Vector2
#undef Color
#undef Rectangle
#undef Camera2D

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREEN_WIDTH 960
#define SCREEN_HEIGHT 540

typedef struct PlatformerAssets {
    AssetRegistry registry;
    AssetPack pack;
    AssetHandle tiles;
    AssetHandle player;
    AssetHandle enemy;
    AssetHandle objects;
    AssetHandle jump;
    AssetHandle stomp;
    AssetHandle switch_sound;
    AssetHandle checkpoint;
    AssetHandle death;
    AssetHandle complete;
} PlatformerAssets;

static EngineStatus read_file(const char *path, Arena *arena, const char **data, size_t *size)
{
    FILE *file = fopen(path, "rb");
    long length;
    void *buffer;
    if (file == NULL) return ENGINE_STATUS_FAILURE;
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); return ENGINE_STATUS_FAILURE; }
    length = ftell(file);
    if (length <= 0 || fseek(file, 0, SEEK_SET) != 0) { fclose(file); return ENGINE_STATUS_FAILURE; }
    buffer = arena_alloc(arena, (size_t)length, 1u);
    if (buffer == NULL) { fclose(file); return ENGINE_STATUS_OUT_OF_MEMORY; }
    if (fread(buffer, 1u, (size_t)length, file) != (size_t)length) {
        fclose(file);
        return ENGINE_STATUS_FAILURE;
    }
    fclose(file);
    *data = (const char *)buffer;
    *size = (size_t)length;
    return ENGINE_STATUS_OK;
}

static AssetHandle acquire(PlatformerAssets *assets, AssetType type, const char *logical,
                           const char *source, int packed)
{
    return packed ? asset_acquire_packed(&assets->registry, &assets->pack, type, logical)
                  : asset_acquire(&assets->registry, type, source);
}

static EngineStatus load_assets(PlatformerAssets *assets, int packed)
{
    assets->tiles = acquire(assets, ASSET_TYPE_TEXTURE, "sprites/tiles.png", "assets/platformer/sprites/tiles.png", packed);
    assets->player = acquire(assets, ASSET_TYPE_TEXTURE, "sprites/player.png", "assets/platformer/sprites/player.png", packed);
    assets->enemy = acquire(assets, ASSET_TYPE_TEXTURE, "sprites/enemy.png", "assets/platformer/sprites/enemy.png", packed);
    assets->objects = acquire(assets, ASSET_TYPE_TEXTURE, "sprites/objects.png", "assets/platformer/sprites/objects.png", packed);
    assets->jump = acquire(assets, ASSET_TYPE_AUDIO, "audio/jump.wav", "assets/platformer/audio/jump.wav", packed);
    assets->stomp = acquire(assets, ASSET_TYPE_AUDIO, "audio/stomp.wav", "assets/platformer/audio/stomp.wav", packed);
    assets->switch_sound = acquire(assets, ASSET_TYPE_AUDIO, "audio/switch.wav", "assets/platformer/audio/switch.wav", packed);
    assets->checkpoint = acquire(assets, ASSET_TYPE_AUDIO, "audio/checkpoint.wav", "assets/platformer/audio/checkpoint.wav", packed);
    assets->death = acquire(assets, ASSET_TYPE_AUDIO, "audio/death.wav", "assets/platformer/audio/death.wav", packed);
    assets->complete = acquire(assets, ASSET_TYPE_AUDIO, "audio/complete.wav", "assets/platformer/audio/complete.wav", packed);
    return assets->tiles && assets->player && assets->enemy && assets->objects && assets->jump &&
           assets->stomp && assets->switch_sound && assets->checkpoint && assets->death && assets->complete
               ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
}

static EngineStatus push_sprite(RenderQueue *queue, AssetHandle texture, float x, float y,
                                float width, float height, int frame, int z)
{
    RenderSprite sprite;
    memset(&sprite, 0, sizeof(sprite));
    sprite.texture = texture;
    sprite.position.x = x;
    sprite.position.y = y;
    sprite.previous_position = sprite.position;
    sprite.size.x = width;
    sprite.size.y = height;
    sprite.source.x = (float)(frame * 32);
    sprite.source.y = 0.0f;
    sprite.source.width = 32.0f;
    sprite.source.height = 32.0f;
    sprite.tint.r = 255u;
    sprite.tint.g = 255u;
    sprite.tint.b = 255u;
    sprite.tint.a = 255u;
    sprite.z = z;
    return render_queue_push(queue, &sprite);
}

static EngineStatus build_render_queue(PlatformerGame *game, PlatformerAssets *assets, RenderQueue *queue)
{
    uint32_t x;
    uint32_t y;
    int player_frame;
    render_queue_clear(queue);
    for (y = 0u; y < game->map.height; ++y) {
        for (x = 0u; x < game->map.width; ++x) {
            const Tile *tile = tilemap_get_const(&game->map, TILE_LAYER_GROUND, (int32_t)x, (int32_t)y);
            if (tile != NULL && tile->id != 0u) {
                if (push_sprite(queue, assets->tiles, (float)x, (float)y, 1.0f, 1.0f,
                                (int)tile->id, 0) != ENGINE_STATUS_OK) return ENGINE_STATUS_OUT_OF_MEMORY;
            }
        }
    }
    if (push_sprite(queue, assets->objects, 23.0f, 11.0f, 1.0f, 1.0f, 0, 1) != ENGINE_STATUS_OK ||
        push_sprite(queue, assets->objects, 29.0f, 11.0f, 1.0f, 1.0f,
                    game->switch_active ? 3 : 1, 1) != ENGINE_STATUS_OK ||
        push_sprite(queue, assets->objects, 45.0f, 11.0f, 1.0f, 1.0f, 3, 1) != ENGINE_STATUS_OK) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    if (!game->switch_active) {
        for (y = 8u; y < 12u; ++y) {
            if (push_sprite(queue, assets->objects, 37.0f, (float)y, 1.0f, 1.0f, 2, 2) != ENGINE_STATUS_OK) {
                return ENGINE_STATUS_OUT_OF_MEMORY;
            }
        }
    }
    if (game->enemy_active) {
        if (push_sprite(queue, assets->enemy, game->enemy.min.x - 0.12f, game->enemy.min.y - 0.18f,
                        1.0f, 1.0f, (int)((game->tick / 12u) % 2u), 3) != ENGINE_STATUS_OK) {
            return ENGINE_STATUS_OUT_OF_MEMORY;
        }
    }
    player_frame = !game->grounded ? 2 : (game->player_velocity.x != 0.0f ? (int)((game->tick / 7u) % 2u) : 0);
    if (push_sprite(queue, assets->player, game->player.min.x - 0.175f, game->player.min.y - 0.10f,
                    1.0f, 1.0f, player_frame, 4) != ENGINE_STATUS_OK) return ENGINE_STATUS_OUT_OF_MEMORY;
    return render_queue_finish(queue, 0.0f);
}

static void restart(PlatformerGame *game)
{
    game->checkpoint = 0;
    game->switch_active = 0;
    game->enemy_active = 1;
    game->completed = 0;
    game->deaths = 0u;
    game->tick = 0u;
    platformer_respawn(game);
}

int main(int argc, char **argv)
{
    const char *pack_path = NULL;
    const char *save_path = "platformer.sav";
    int packed = 0;
    int frame_limit = 0;
    int frames = 0;
    int arg;
    int result = 1;
    Arena loading;
    Arena presentation;
    PlatformerGame game;
    PlatformerAssets assets;
    RaylibPlatform *platform;
    RenderQueue render_queue;
    Camera2D camera;
    const char *map_json;
    size_t map_size;
    EngineStatus status;
    double accumulator = 0.0;
    Vector2 camera_target;
    memset(&loading, 0, sizeof(loading));
    memset(&presentation, 0, sizeof(presentation));
    memset(&game, 0, sizeof(game));
    memset(&assets, 0, sizeof(assets));
    for (arg = 1; arg < argc; ++arg) {
        if (strcmp(argv[arg], "--pack") == 0 && arg + 1 < argc) {
            packed = 1;
            pack_path = argv[++arg];
        } else if (strcmp(argv[arg], "--save") == 0 && arg + 1 < argc) {
            save_path = argv[++arg];
        } else if (strcmp(argv[arg], "--frames") == 0 && arg + 1 < argc) {
            frame_limit = atoi(argv[++arg]);
        } else {
            fprintf(stderr, "Usage: engine_platformer [--pack archive.hha] [--save file.sav] [--frames N]\n");
            return 2;
        }
    }
    if (arena_init(&loading, 8u * 1024u * 1024u) != ENGINE_STATUS_OK ||
        arena_init(&presentation, 2u * 1024u * 1024u) != ENGINE_STATUS_OK) goto cleanup;
    if (packed) {
        AssetPackEntry map_entry;
        if (asset_pack_load(pack_path, &loading, &assets.pack) != ENGINE_STATUS_OK ||
            asset_pack_find(&assets.pack, ASSET_TYPE_JSON, "maps/level01.json", &map_entry) == NULL) {
            fprintf(stderr, "Cannot load platformer map from %s\n", pack_path);
            goto cleanup;
        }
        map_json = (const char *)map_entry.data;
        map_size = map_entry.size;
    } else {
        status = read_file("assets/platformer/maps/level01.json", &loading, &map_json, &map_size);
        if (status != ENGINE_STATUS_OK) {
            fprintf(stderr, "Cannot load assets/platformer/maps/level01.json\n");
            goto cleanup;
        }
    }
    status = platformer_init(&game, map_json, map_size);
    if (status != ENGINE_STATUS_OK) {
        fprintf(stderr, "Game initialization failed: %s\n", engine_status_string(status));
        goto cleanup;
    }
    if (asset_registry_init(&assets.registry, &game.arena, 16u) != ENGINE_STATUS_OK ||
        load_assets(&assets, packed) != ENGINE_STATUS_OK) {
        fprintf(stderr, "Asset initialization failed\n");
        goto cleanup;
    }
    if (FileExists(save_path)) {
        status = platformer_load(&game, save_path);
        if (status != ENGINE_STATUS_OK) fprintf(stderr, "Save ignored: %s\n", engine_status_string(status));
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Hybrid Human AI 2D - Lantern Run");
    InitAudioDevice();
    SetTargetFPS(60);
    platform = (RaylibPlatform *)arena_alloc(&presentation, raylib_platform_size(), _Alignof(void *));
    if (platform == NULL || raylib_platform_init(platform, &presentation, &assets.registry, 4u, 8u, 1u) != ENGINE_STATUS_OK ||
        render_queue_init(&render_queue, &presentation, 1024u) != ENGINE_STATUS_OK) {
        fprintf(stderr, "Presentation initialization failed\n");
        CloseAudioDevice();
        CloseWindow();
        goto cleanup;
    }
    camera_target.x = game.player.min.x;
    camera_target.y = game.player.min.y;
    camera_init(&camera, camera_target, (Vector2){SCREEN_WIDTH, SCREEN_HEIGHT},
                (Vector2){0.0f, 0.0f}, (Vector2){(float)game.map.width, (float)game.map.height});
    camera.zoom = (float)SCREEN_HEIGHT / 10.0f;
    camera.smoothing = 12.0f;
    while (!WindowShouldClose()) {
        double frame_time = (double)GetFrameTime();
        uint32_t frame_events = 0u;
        InputPhysicalState physical;
        if (frame_time > 0.10) frame_time = 0.10;
        accumulator += frame_time;
        memset(&physical, 0, sizeof(physical));
        physical.keys[263] = (uint8_t)IsKeyDown(KEY_LEFT);
        physical.keys[65] = (uint8_t)IsKeyDown(KEY_A);
        physical.keys[262] = (uint8_t)IsKeyDown(KEY_RIGHT);
        physical.keys[68] = (uint8_t)IsKeyDown(KEY_D);
        physical.keys[32] = (uint8_t)IsKeyDown(KEY_SPACE);
        physical.keys[265] = (uint8_t)IsKeyDown(KEY_UP);
        physical.keys[87] = (uint8_t)IsKeyDown(KEY_W);
        physical.keys[69] = (uint8_t)IsKeyDown(KEY_E);
        while (accumulator >= ENGINE_DEFAULT_FIXED_DELTA) {
            if (platformer_tick(&game, &physical) != ENGINE_STATUS_OK) goto run_cleanup;
            frame_events |= game.events;
            accumulator -= ENGINE_DEFAULT_FIXED_DELTA;
        }
        if (IsKeyPressed(KEY_F5)) (void)platformer_save(&game, save_path);
        if (IsKeyPressed(KEY_F9)) (void)platformer_load(&game, save_path);
        if (IsKeyPressed(KEY_R)) restart(&game);
        if ((frame_events & PLATFORMER_EVENT_CHECKPOINT) != 0u) (void)platformer_save(&game, save_path);
        if ((frame_events & PLATFORMER_EVENT_JUMP) != 0u) (void)raylib_platform_play_sfx(platform, assets.jump, AUDIO_GROUP_SFX);
        if ((frame_events & PLATFORMER_EVENT_STOMP) != 0u) (void)raylib_platform_play_sfx(platform, assets.stomp, AUDIO_GROUP_SFX);
        if ((frame_events & PLATFORMER_EVENT_SWITCH) != 0u) (void)raylib_platform_play_sfx(platform, assets.switch_sound, AUDIO_GROUP_SFX);
        if ((frame_events & PLATFORMER_EVENT_CHECKPOINT) != 0u) (void)raylib_platform_play_sfx(platform, assets.checkpoint, AUDIO_GROUP_SFX);
        if ((frame_events & PLATFORMER_EVENT_DEATH) != 0u) (void)raylib_platform_play_sfx(platform, assets.death, AUDIO_GROUP_SFX);
        if ((frame_events & PLATFORMER_EVENT_COMPLETE) != 0u) (void)raylib_platform_play_sfx(platform, assets.complete, AUDIO_GROUP_UI);
        raylib_platform_update_audio(platform);
        camera.viewport.x = (float)GetScreenWidth();
        camera.viewport.y = (float)GetScreenHeight();
        camera.zoom = (float)GetScreenHeight() / 10.0f;
        camera_target.x = game.player.min.x + 0.5f;
        camera_target.y = game.player.min.y;
        camera_update(&camera, camera_target, (float)frame_time);
        if (build_render_queue(&game, &assets, &render_queue) != ENGINE_STATUS_OK) goto run_cleanup;
        BeginDrawing();
        ClearBackground((RaylibColor){20, 28, 48, 255});
        (void)raylib_platform_draw(platform, &render_queue, &camera);
        DrawRectangle(12, 12, 350, 64, (RaylibColor){10, 16, 30, 210});
        DrawText("LANTERN RUN   A/D move   Space jump   E switch", 24, 22, 18, (RaylibColor){235, 239, 244, 255});
        DrawText(TextFormat("Deaths: %u   F5 save  F9 load  R restart", game.deaths), 24, 48, 16,
                 (RaylibColor){177, 197, 215, 255});
        if (!game.switch_active && game.player.min.x > 27.5f && game.player.min.x < 30.5f) {
            DrawText("Press E to open the gate", 24, 88, 22, (RaylibColor){255, 221, 128, 255});
        }
        if (game.completed) {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (RaylibColor){8, 15, 25, 180});
            DrawText("LEVEL COMPLETE!", GetScreenWidth() / 2 - 180, GetScreenHeight() / 2 - 50, 42,
                     (RaylibColor){129, 236, 174, 255});
            DrawText("Press R to play again or Esc to exit", GetScreenWidth() / 2 - 190,
                     GetScreenHeight() / 2 + 15, 24, (RaylibColor){235, 239, 244, 255});
        }
        EndDrawing();
        ++frames;
        if (frame_limit > 0 && frames >= frame_limit) break;
    }
    result = 0;
run_cleanup:
    raylib_platform_shutdown(platform);
    CloseAudioDevice();
    CloseWindow();
cleanup:
    platformer_shutdown(&game);
    arena_free(&presentation);
    arena_free(&loading);
    return result;
}
