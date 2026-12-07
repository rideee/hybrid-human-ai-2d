/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_AUDIO_H
#define ENGINE_AUDIO_H

#include "engine/assets.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

typedef enum AudioGroup {
    AUDIO_GROUP_MUSIC = 0,
    AUDIO_GROUP_SFX = 1,
    AUDIO_GROUP_UI = 2,
    AUDIO_GROUP_COUNT = 3
} AudioGroup;

typedef struct AudioPcm {
    uint16_t channels;
    uint32_t sample_rate;
    uint32_t frame_count;
    const int16_t *samples;
} AudioPcm;

typedef struct AudioVoice {
    AssetHandle asset;
    AudioPcm pcm;
    AudioGroup group;
    uint32_t cursor;
    uint8_t active;
    uint8_t looping;
} AudioVoice;

typedef struct AudioMixer {
    AudioVoice *voices;
    uint32_t capacity;
    float master_volume;
    float group_volume[AUDIO_GROUP_COUNT];
} AudioMixer;

EngineStatus ENGINE_CALL audio_mixer_init(AudioMixer *mixer,
                                         Arena *arena,
                                         uint32_t voice_capacity);
EngineStatus ENGINE_CALL audio_set_volume(AudioMixer *mixer,
                                         AudioGroup group,
                                         float volume);
void ENGINE_CALL audio_set_master_volume(AudioMixer *mixer, float volume);
EngineStatus ENGINE_CALL audio_play(AudioMixer *mixer,
                                   AudioGroup group,
                                   const AssetRegistry *assets,
                                   AssetHandle asset,
                                   AudioPcm pcm,
                                   int looping);
void ENGINE_CALL audio_stop_group(AudioMixer *mixer, AudioGroup group);
void ENGINE_CALL audio_stop_scene(AudioMixer *mixer);
/* Mixes interleaved signed PCM frames without changing gameplay state. */
void ENGINE_CALL audio_mix(AudioMixer *mixer,
                           const AssetRegistry *assets,
                           int16_t *output,
                           uint32_t frame_count,
                           uint16_t output_channels);

#endif /* ENGINE_AUDIO_H */
