/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/raylib_platform.h"

/* Keep Raylib's C names private so they cannot collide with engine contracts. */
#define Vector2 RaylibVector2
#define Color RaylibColor
#define Rectangle RaylibRectangle
#define Camera2D RaylibCamera2D
#include "raylib.h"
#undef Vector2
#undef Color
#undef Rectangle
#undef Camera2D

#include <limits.h>
#include <string.h>

typedef struct RaylibTextureSlot {
    AssetHandle asset;
    Texture2D value;
} RaylibTextureSlot;

typedef struct RaylibSoundSlot {
    AssetHandle asset;
    Sound value;
} RaylibSoundSlot;

typedef struct RaylibMusicSlot {
    AssetHandle asset;
    Music value;
} RaylibMusicSlot;

struct RaylibPlatform {
    const AssetRegistry *assets;
    RaylibTextureSlot *textures;
    RaylibSoundSlot *sounds;
    RaylibMusicSlot *music;
    uint32_t texture_capacity;
    uint32_t sound_capacity;
    uint32_t music_capacity;
    float master_volume;
    float group_volume[AUDIO_GROUP_COUNT];
};

static EngineStatus raylib_asset_bytes(const RaylibPlatform *platform,
                                       AssetHandle asset,
                                       AssetType type,
                                       const unsigned char **data,
                                       int *size,
                                       const char **extension)
{
    size_t asset_size = 0u;
    const void *bytes;
    if (platform == NULL || data == NULL || size == NULL || extension == NULL ||
        !asset_handle_valid(platform->assets, asset) || asset_handle_type(asset) != type) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    bytes = asset_data(platform->assets, asset, &asset_size);
    if (bytes == NULL || asset_size == 0u || asset_size > (size_t)INT_MAX) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    *data = (const unsigned char *)bytes;
    *size = (int)asset_size;
    *extension = GetFileExtension(platform->assets->entries[asset_handle_index(asset)].path);
    if (*extension == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    return ENGINE_STATUS_OK;
}

size_t ENGINE_CALL raylib_platform_size(void)
{
    return sizeof(RaylibPlatform);
}

EngineStatus ENGINE_CALL raylib_platform_init(RaylibPlatform *platform,
                                             Arena *arena,
                                             const AssetRegistry *assets,
                                             uint32_t texture_capacity,
                                             uint32_t sound_capacity,
                                             uint32_t music_capacity)
{
    if (platform == NULL || arena == NULL || assets == NULL || texture_capacity == 0u ||
        sound_capacity == 0u || music_capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(platform, 0, sizeof(*platform));
    platform->textures = (RaylibTextureSlot *)arena_alloc(
        arena, (size_t)texture_capacity * sizeof(RaylibTextureSlot),
        _Alignof(RaylibTextureSlot));
    platform->sounds = (RaylibSoundSlot *)arena_alloc(
        arena, (size_t)sound_capacity * sizeof(RaylibSoundSlot), _Alignof(RaylibSoundSlot));
    platform->music = (RaylibMusicSlot *)arena_alloc(
        arena, (size_t)music_capacity * sizeof(RaylibMusicSlot), _Alignof(RaylibMusicSlot));
    if (platform->textures == NULL || platform->sounds == NULL || platform->music == NULL) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    memset(platform->textures, 0, (size_t)texture_capacity * sizeof(RaylibTextureSlot));
    memset(platform->sounds, 0, (size_t)sound_capacity * sizeof(RaylibSoundSlot));
    memset(platform->music, 0, (size_t)music_capacity * sizeof(RaylibMusicSlot));
    platform->assets = assets;
    platform->texture_capacity = texture_capacity;
    platform->sound_capacity = sound_capacity;
    platform->music_capacity = music_capacity;
    platform->master_volume = 1.0f;
    platform->group_volume[AUDIO_GROUP_MUSIC] = 1.0f;
    platform->group_volume[AUDIO_GROUP_SFX] = 1.0f;
    platform->group_volume[AUDIO_GROUP_UI] = 1.0f;
    return ENGINE_STATUS_OK;
}

static RaylibTextureSlot *raylib_texture_slot(RaylibPlatform *platform, AssetHandle asset)
{
    uint32_t i;
    RaylibTextureSlot *free_slot = NULL;
    for (i = 0u; i < platform->texture_capacity; ++i) {
        if (platform->textures[i].asset == asset) return &platform->textures[i];
        if (free_slot == NULL && platform->textures[i].asset == ASSET_INVALID_HANDLE) {
            free_slot = &platform->textures[i];
        }
    }
    return free_slot;
}

static RaylibSoundSlot *raylib_sound_slot(RaylibPlatform *platform, AssetHandle asset)
{
    uint32_t i;
    RaylibSoundSlot *free_slot = NULL;
    for (i = 0u; i < platform->sound_capacity; ++i) {
        if (platform->sounds[i].asset == asset) return &platform->sounds[i];
        if (free_slot == NULL && platform->sounds[i].asset == ASSET_INVALID_HANDLE) {
            free_slot = &platform->sounds[i];
        }
    }
    return free_slot;
}

static RaylibMusicSlot *raylib_music_slot(RaylibPlatform *platform, AssetHandle asset)
{
    uint32_t i;
    RaylibMusicSlot *free_slot = NULL;
    for (i = 0u; i < platform->music_capacity; ++i) {
        if (platform->music[i].asset == asset) return &platform->music[i];
        if (free_slot == NULL && platform->music[i].asset == ASSET_INVALID_HANDLE) {
            free_slot = &platform->music[i];
        }
    }
    return free_slot;
}

EngineStatus ENGINE_CALL raylib_platform_load_texture(RaylibPlatform *platform,
                                                     AssetHandle texture)
{
    const unsigned char *data;
    const char *extension;
    int size;
    EngineStatus status = raylib_asset_bytes(platform, texture, ASSET_TYPE_TEXTURE,
                                             &data, &size, &extension);
    RaylibTextureSlot *slot;
    Image image;
    if (status != ENGINE_STATUS_OK) return status;
    slot = raylib_texture_slot(platform, texture);
    if (slot == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    if (slot->asset == texture) return ENGINE_STATUS_OK;
    image = LoadImageFromMemory(extension, data, size);
    if (!IsImageValid(image)) return ENGINE_STATUS_FAILURE;
    slot->value = LoadTextureFromImage(image);
    UnloadImage(image);
    if (!IsTextureValid(slot->value)) return ENGINE_STATUS_FAILURE;
    slot->asset = texture;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL raylib_platform_load_sound(RaylibPlatform *platform,
                                                   AssetHandle sound)
{
    const unsigned char *data;
    const char *extension;
    int size;
    EngineStatus status = raylib_asset_bytes(platform, sound, ASSET_TYPE_AUDIO,
                                             &data, &size, &extension);
    RaylibSoundSlot *slot;
    Wave wave;
    if (status != ENGINE_STATUS_OK) return status;
    slot = raylib_sound_slot(platform, sound);
    if (slot == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    if (slot->asset == sound) return ENGINE_STATUS_OK;
    wave = LoadWaveFromMemory(extension, data, size);
    if (!IsWaveValid(wave)) return ENGINE_STATUS_FAILURE;
    slot->value = LoadSoundFromWave(wave);
    UnloadWave(wave);
    if (!IsSoundValid(slot->value)) return ENGINE_STATUS_FAILURE;
    slot->asset = sound;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL raylib_platform_load_music(RaylibPlatform *platform,
                                                   AssetHandle music)
{
    const unsigned char *data;
    const char *extension;
    int size;
    EngineStatus status = raylib_asset_bytes(platform, music, ASSET_TYPE_AUDIO,
                                             &data, &size, &extension);
    RaylibMusicSlot *slot;
    if (status != ENGINE_STATUS_OK) return status;
    slot = raylib_music_slot(platform, music);
    if (slot == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    if (slot->asset == music) return ENGINE_STATUS_OK;
    slot->value = LoadMusicStreamFromMemory(extension, data, size);
    if (!IsMusicValid(slot->value)) return ENGINE_STATUS_FAILURE;
    slot->asset = music;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL raylib_platform_unload(RaylibPlatform *platform,
                                               AssetHandle asset)
{
    uint32_t i;
    int found = 0;
    if (platform == NULL || asset == ASSET_INVALID_HANDLE) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    for (i = 0u; i < platform->texture_capacity; ++i) {
        if (platform->textures[i].asset == asset) {
            UnloadTexture(platform->textures[i].value);
            memset(&platform->textures[i], 0, sizeof(platform->textures[i]));
            found = 1;
        }
    }
    for (i = 0u; i < platform->sound_capacity; ++i) {
        if (platform->sounds[i].asset == asset) {
            StopSound(platform->sounds[i].value);
            UnloadSound(platform->sounds[i].value);
            memset(&platform->sounds[i], 0, sizeof(platform->sounds[i]));
            found = 1;
        }
    }
    for (i = 0u; i < platform->music_capacity; ++i) {
        if (platform->music[i].asset == asset) {
            StopMusicStream(platform->music[i].value);
            UnloadMusicStream(platform->music[i].value);
            memset(&platform->music[i], 0, sizeof(platform->music[i]));
            found = 1;
        }
    }
    return found ? ENGINE_STATUS_OK : ENGINE_STATUS_INVALID_ARGUMENT;
}

void ENGINE_CALL raylib_platform_shutdown(RaylibPlatform *platform)
{
    uint32_t i;
    if (platform == NULL) return;
    for (i = 0u; i < platform->texture_capacity; ++i) {
        if (platform->textures[i].asset != ASSET_INVALID_HANDLE) {
            UnloadTexture(platform->textures[i].value);
        }
    }
    for (i = 0u; i < platform->sound_capacity; ++i) {
        if (platform->sounds[i].asset != ASSET_INVALID_HANDLE) {
            StopSound(platform->sounds[i].value);
            UnloadSound(platform->sounds[i].value);
        }
    }
    for (i = 0u; i < platform->music_capacity; ++i) {
        if (platform->music[i].asset != ASSET_INVALID_HANDLE) {
            StopMusicStream(platform->music[i].value);
            UnloadMusicStream(platform->music[i].value);
        }
    }
    memset(platform, 0, sizeof(*platform));
}

RenderStats ENGINE_CALL raylib_platform_draw(RaylibPlatform *platform,
                                            const RenderQueue *queue,
                                            const Camera2D *camera)
{
    RenderStats stats;
    RaylibCamera2D target;
    Vector2 center;
    Aabb view;
    Vector2 half;
    uint32_t i;
    memset(&stats, 0, sizeof(stats));
    if (platform == NULL || queue == NULL || camera == NULL || camera->zoom <= 0.0f) {
        return stats;
    }
    center = camera_render_position(camera);
    half.x = camera->viewport.x / (2.0f * camera->zoom);
    half.y = camera->viewport.y / (2.0f * camera->zoom);
    view.min.x = center.x - half.x;
    view.min.y = center.y - half.y;
    view.max.x = center.x + half.x;
    view.max.y = center.y + half.y;
    stats = render_measure(queue, view, NULL, NULL, 0u);
    target.offset.x = camera->viewport.x * 0.5f;
    target.offset.y = camera->viewport.y * 0.5f;
    target.target.x = center.x;
    target.target.y = center.y;
    target.rotation = 0.0f;
    target.zoom = camera->zoom;
    BeginMode2D(target);
    for (i = 0u; i < queue->count; ++i) {
        const RenderSprite *sprite = &queue->sprites[i];
        RaylibTextureSlot *slot;
        RaylibRectangle source;
        RaylibRectangle destination;
        RaylibVector2 origin;
        RaylibColor tint;
        Aabb bounds;
        bounds.min = sprite->position;
        bounds.max.x = sprite->position.x + sprite->size.x;
        bounds.max.y = sprite->position.y + sprite->size.y;
        if (!aabb_overlap(bounds, view)) continue;
        if (raylib_platform_load_texture(platform, sprite->texture) != ENGINE_STATUS_OK) {
            continue;
        }
        slot = raylib_texture_slot(platform, sprite->texture);
        source.x = sprite->source.x;
        source.y = sprite->source.y;
        source.width = sprite->source.width != 0.0f ? sprite->source.width
                                                   : (float)slot->value.width;
        source.height = sprite->source.height != 0.0f ? sprite->source.height
                                                     : (float)slot->value.height;
        destination.x = sprite->position.x;
        destination.y = sprite->position.y;
        destination.width = sprite->size.x;
        destination.height = sprite->size.y;
        origin.x = 0.0f;
        origin.y = 0.0f;
        tint.r = sprite->tint.r;
        tint.g = sprite->tint.g;
        tint.b = sprite->tint.b;
        tint.a = sprite->tint.a;
        DrawTexturePro(slot->value, source, destination, origin, 0.0f, tint);
    }
    EndMode2D();
    return stats;
}

EngineStatus ENGINE_CALL raylib_platform_play_sfx(RaylibPlatform *platform,
                                                 AssetHandle sound,
                                                 AudioGroup group)
{
    EngineStatus status;
    RaylibSoundSlot *slot;
    if (platform == NULL || (group != AUDIO_GROUP_SFX && group != AUDIO_GROUP_UI)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    status = raylib_platform_load_sound(platform, sound);
    if (status != ENGINE_STATUS_OK) return status;
    slot = raylib_sound_slot(platform, sound);
    SetSoundVolume(slot->value, platform->master_volume * platform->group_volume[group]);
    PlaySound(slot->value);
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL raylib_platform_play_music(RaylibPlatform *platform,
                                                   AssetHandle music,
                                                   int looping)
{
    EngineStatus status = raylib_platform_load_music(platform, music);
    RaylibMusicSlot *slot;
    if (status != ENGINE_STATUS_OK) return status;
    slot = raylib_music_slot(platform, music);
    StopMusicStream(slot->value);
    slot->value.looping = looping != 0;
    SetMusicVolume(slot->value,
                   platform->master_volume * platform->group_volume[AUDIO_GROUP_MUSIC]);
    PlayMusicStream(slot->value);
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL raylib_platform_set_volumes(RaylibPlatform *platform,
                                            const AudioMixer *mixer)
{
    if (platform == NULL || mixer == NULL) return;
    platform->master_volume = mixer->master_volume;
    platform->group_volume[AUDIO_GROUP_MUSIC] = mixer->group_volume[AUDIO_GROUP_MUSIC];
    platform->group_volume[AUDIO_GROUP_SFX] = mixer->group_volume[AUDIO_GROUP_SFX];
    platform->group_volume[AUDIO_GROUP_UI] = mixer->group_volume[AUDIO_GROUP_UI];
}

void ENGINE_CALL raylib_platform_update_audio(RaylibPlatform *platform)
{
    uint32_t i;
    if (platform == NULL) return;
    for (i = 0u; i < platform->music_capacity; ++i) {
        if (platform->music[i].asset != ASSET_INVALID_HANDLE &&
            IsMusicStreamPlaying(platform->music[i].value)) {
            SetMusicVolume(platform->music[i].value,
                           platform->master_volume * platform->group_volume[AUDIO_GROUP_MUSIC]);
            UpdateMusicStream(platform->music[i].value);
        }
    }
}

void ENGINE_CALL raylib_platform_stop_scene(RaylibPlatform *platform)
{
    uint32_t i;
    if (platform == NULL) return;
    for (i = 0u; i < platform->sound_capacity; ++i) {
        if (platform->sounds[i].asset != ASSET_INVALID_HANDLE &&
            IsSoundPlaying(platform->sounds[i].value)) {
            StopSound(platform->sounds[i].value);
        }
    }
    for (i = 0u; i < platform->music_capacity; ++i) {
        if (platform->music[i].asset != ASSET_INVALID_HANDLE &&
            IsMusicStreamPlaying(platform->music[i].value)) {
            StopMusicStream(platform->music[i].value);
        }
    }
}
