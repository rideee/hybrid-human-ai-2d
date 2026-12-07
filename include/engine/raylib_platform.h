/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_RAYLIB_PLATFORM_H
#define ENGINE_RAYLIB_PLATFORM_H

#include "engine/audio.h"
#include "engine/camera.h"
#include "engine/render.h"

#include <stddef.h>
#include <stdint.h>

/* Opaque adapter: no Raylib type appears in the engine's public contracts. */
typedef struct RaylibPlatform RaylibPlatform;

size_t ENGINE_CALL raylib_platform_size(void);
EngineStatus ENGINE_CALL raylib_platform_init(RaylibPlatform *platform,
                                             Arena *arena,
                                             const AssetRegistry *assets,
                                             uint32_t texture_capacity,
                                             uint32_t sound_capacity,
                                             uint32_t music_capacity);
void ENGINE_CALL raylib_platform_shutdown(RaylibPlatform *platform);

EngineStatus ENGINE_CALL raylib_platform_load_texture(RaylibPlatform *platform,
                                                     AssetHandle texture);
EngineStatus ENGINE_CALL raylib_platform_load_sound(RaylibPlatform *platform,
                                                   AssetHandle sound);
EngineStatus ENGINE_CALL raylib_platform_load_music(RaylibPlatform *platform,
                                                   AssetHandle music);
EngineStatus ENGINE_CALL raylib_platform_unload(RaylibPlatform *platform,
                                               AssetHandle asset);

/* Queue must be finalized; drawing begins and ends its own Raylib 2D mode. */
RenderStats ENGINE_CALL raylib_platform_draw(RaylibPlatform *platform,
                                            const RenderQueue *queue,
                                            const Camera2D *camera);
EngineStatus ENGINE_CALL raylib_platform_play_sfx(RaylibPlatform *platform,
                                                 AssetHandle sound,
                                                 AudioGroup group);
EngineStatus ENGINE_CALL raylib_platform_play_music(RaylibPlatform *platform,
                                                   AssetHandle music,
                                                   int looping);
void ENGINE_CALL raylib_platform_set_volumes(RaylibPlatform *platform,
                                            const AudioMixer *mixer);
void ENGINE_CALL raylib_platform_update_audio(RaylibPlatform *platform);
void ENGINE_CALL raylib_platform_stop_scene(RaylibPlatform *platform);

#endif /* ENGINE_RAYLIB_PLATFORM_H */
