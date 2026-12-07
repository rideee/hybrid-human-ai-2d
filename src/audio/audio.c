/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/audio.h"

#include <string.h>

static float audio_clamp_volume(float volume)
{
    if (volume < 0.0f) return 0.0f;
    if (volume > 1.0f) return 1.0f;
    return volume;
}

static int audio_pcm_valid(AudioPcm pcm)
{
    return (pcm.channels == 1u || pcm.channels == 2u) && pcm.sample_rate > 0u &&
           pcm.frame_count > 0u && pcm.samples != NULL;
}

EngineStatus ENGINE_CALL audio_mixer_init(AudioMixer *mixer,
                                         Arena *arena,
                                         uint32_t voice_capacity)
{
    if (mixer == NULL || arena == NULL || voice_capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(mixer, 0, sizeof(*mixer));
    mixer->voices = (AudioVoice *)arena_alloc(arena,
                                              (size_t)voice_capacity * sizeof(AudioVoice),
                                              _Alignof(AudioVoice));
    if (mixer->voices == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memset(mixer->voices, 0, (size_t)voice_capacity * sizeof(AudioVoice));
    mixer->capacity = voice_capacity;
    mixer->master_volume = 1.0f;
    mixer->group_volume[AUDIO_GROUP_MUSIC] = 1.0f;
    mixer->group_volume[AUDIO_GROUP_SFX] = 1.0f;
    mixer->group_volume[AUDIO_GROUP_UI] = 1.0f;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL audio_set_volume(AudioMixer *mixer,
                                         AudioGroup group,
                                         float volume)
{
    if (mixer == NULL || group < 0 || group >= AUDIO_GROUP_COUNT) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    mixer->group_volume[group] = audio_clamp_volume(volume);
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL audio_set_master_volume(AudioMixer *mixer, float volume)
{
    if (mixer != NULL) mixer->master_volume = audio_clamp_volume(volume);
}

EngineStatus ENGINE_CALL audio_play(AudioMixer *mixer,
                                   AudioGroup group,
                                   const AssetRegistry *assets,
                                   AssetHandle asset,
                                   AudioPcm pcm,
                                   int looping)
{
    uint32_t i;
    if (mixer == NULL || group < 0 || group >= AUDIO_GROUP_COUNT ||
        !asset_handle_valid(assets, asset) || asset_handle_type(asset) != ASSET_TYPE_AUDIO ||
        !audio_pcm_valid(pcm)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    for (i = 0u; i < mixer->capacity; ++i) {
        AudioVoice *voice = &mixer->voices[i];
        if (!voice->active) {
            memset(voice, 0, sizeof(*voice));
            voice->asset = asset;
            voice->pcm = pcm;
            voice->group = group;
            voice->active = 1u;
            voice->looping = looping != 0 ? 1u : 0u;
            return ENGINE_STATUS_OK;
        }
    }
    return ENGINE_STATUS_OUT_OF_MEMORY;
}

void ENGINE_CALL audio_stop_group(AudioMixer *mixer, AudioGroup group)
{
    uint32_t i;
    if (mixer == NULL || group < 0 || group >= AUDIO_GROUP_COUNT) return;
    for (i = 0u; i < mixer->capacity; ++i) {
        if (mixer->voices[i].active && mixer->voices[i].group == group) {
            mixer->voices[i].active = 0u;
        }
    }
}

void ENGINE_CALL audio_stop_scene(AudioMixer *mixer)
{
    uint32_t i;
    if (mixer == NULL) return;
    for (i = 0u; i < mixer->capacity; ++i) mixer->voices[i].active = 0u;
}

static int16_t audio_saturation(int64_t sample)
{
    if (sample > INT16_MAX) return INT16_MAX;
    if (sample < INT16_MIN) return INT16_MIN;
    return (int16_t)sample;
}

void ENGINE_CALL audio_mix(AudioMixer *mixer,
                           const AssetRegistry *assets,
                           int16_t *output,
                           uint32_t frame_count,
                           uint16_t output_channels)
{
    uint32_t frame;
    uint32_t i;
    if (output == NULL || frame_count == 0u) return;
    memset(output, 0, (size_t)frame_count * output_channels * sizeof(int16_t));
    if (mixer == NULL || (output_channels != 1u && output_channels != 2u)) return;
    for (i = 0u; i < mixer->capacity; ++i) {
        AudioVoice *voice = &mixer->voices[i];
        if (voice->active && (!asset_handle_valid(assets, voice->asset) ||
                              asset_handle_type(voice->asset) != ASSET_TYPE_AUDIO)) {
            voice->active = 0u;
        }
    }
    for (frame = 0u; frame < frame_count; ++frame) {
        int64_t mixed[2] = {0, 0};
        for (i = 0u; i < mixer->capacity; ++i) {
            AudioVoice *voice = &mixer->voices[i];
            const int16_t *sample;
            float volume;
            if (!voice->active) continue;
            sample = &voice->pcm.samples[(size_t)voice->cursor * voice->pcm.channels];
            volume = mixer->master_volume * mixer->group_volume[voice->group];
            if (output_channels == 1u) {
                int32_t mono = voice->pcm.channels == 1u
                                   ? sample[0]
                                   : ((int32_t)sample[0] + sample[1]) / 2;
                mixed[0] += (int64_t)((float)mono * volume);
            } else if (voice->pcm.channels == 1u) {
                mixed[0] += (int64_t)((float)sample[0] * volume);
                mixed[1] += (int64_t)((float)sample[0] * volume);
            } else {
                mixed[0] += (int64_t)((float)sample[0] * volume);
                mixed[1] += (int64_t)((float)sample[1] * volume);
            }
            voice->cursor += 1u;
            if (voice->cursor >= voice->pcm.frame_count) {
                if (voice->looping) {
                    voice->cursor = 0u;
                } else {
                    voice->active = 0u;
                }
            }
        }
        output[(size_t)frame * output_channels] = audio_saturation(mixed[0]);
        if (output_channels == 2u) {
            output[(size_t)frame * output_channels + 1u] = audio_saturation(mixed[1]);
        }
    }
}
