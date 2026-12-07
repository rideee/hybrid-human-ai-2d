/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/audio.h"
#include "engine/camera.h"
#include "engine/render.h"

#include <math.h>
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

static Vector2 vec2(float x, float y)
{
    Vector2 value;
    value.x = x;
    value.y = y;
    return value;
}

static int near_float(float a, float b)
{
    return fabsf(a - b) < 0.0001f;
}

static AssetHandle texture_handle(uint32_t index)
{
    return (uint32_t)ASSET_TYPE_TEXTURE << 24u | 1u << 12u | index;
}

static RenderSprite sprite(AssetHandle texture, float x, int32_t z)
{
    RenderSprite value;
    memset(&value, 0, sizeof(value));
    value.texture = texture;
    value.position = vec2(x, 0.0f);
    value.previous_position = value.position;
    value.size = vec2(8.0f, 8.0f);
    value.tint.r = 255u;
    value.tint.g = 255u;
    value.tint.b = 255u;
    value.tint.a = 255u;
    value.z = z;
    return value;
}

static int test_render_order_interpolation_and_batching(void)
{
    Arena arena;
    RenderQueue queue;
    RenderSprite value;
    RenderStats stats;
    Aabb view;
    uint32_t offsets[4] = {0u, 0u, 0u, 0u};
    uint32_t counts[4] = {0u, 0u, 0u, 0u};
    Vector2 previous = vec2(10.0f, 20.0f);
    Vector2 current = vec2(20.0f, 40.0f);
    Vector2 interpolated;
    uint32_t i;
    CHECK(arena_init(&arena, 65536u) == ENGINE_STATUS_OK);
    CHECK(render_queue_init(&queue, &arena, 8u) == ENGINE_STATUS_OK);
    value = sprite(texture_handle(1u), 20.0f, 0);
    CHECK(render_queue_push(&queue, &value) == ENGINE_STATUS_OK);
    value = sprite(texture_handle(0u), 30.0f, -1);
    CHECK(render_queue_push(&queue, &value) == ENGINE_STATUS_OK);
    value = sprite(texture_handle(0u), 40.0f, 0);
    CHECK(render_queue_push(&queue, &value) == ENGINE_STATUS_OK);
    value = sprite(texture_handle(0u), 50.0f, 0);
    CHECK(render_queue_push(&queue, &value) == ENGINE_STATUS_OK);
    interpolated = render_interpolate(previous, current, 0.25f);
    CHECK(near_float(interpolated.x, 12.5f) && near_float(interpolated.y, 25.0f));
    CHECK(previous.x == 10.0f && current.x == 20.0f);
    queue.sprites[0].previous_position = previous;
    queue.sprites[0].position = current;
    CHECK(render_queue_finish(&queue, 0.5f) == ENGINE_STATUS_OK);
    CHECK(queue.sprites[0].z == -1 && queue.sprites[1].texture == texture_handle(0u));
    CHECK(queue.sprites[2].texture == texture_handle(0u));
    CHECK(queue.sprites[1].sequence < queue.sprites[2].sequence);
    CHECK(near_float(queue.sprites[3].position.x, 15.0f));
    CHECK(queue.sprites[3].previous_position.x == 10.0f);
    CHECK(render_queue_finish(&queue, 0.5f) == ENGINE_STATUS_OK);
    CHECK(queue.sprites[1].sequence < queue.sprites[2].sequence);

    render_queue_clear(&queue);
    for (i = 0u; i < 6u; ++i) {
        value = sprite(texture_handle(i % 2u), 10.0f + 16.0f * (float)i, 0);
        value.source.x = 8.0f;
        value.source.y = 0.0f;
        value.source.width = 8.0f;
        value.source.height = 8.0f;
        CHECK(render_queue_push(&queue, &value) == ENGINE_STATUS_OK);
    }
    value = sprite(texture_handle(0u), 1000.0f, 0);
    CHECK(render_queue_push(&queue, &value) == ENGINE_STATUS_OK);
    CHECK(render_queue_finish(&queue, 1.0f) == ENGINE_STATUS_OK);
    view.min = vec2(0.0f, -1.0f);
    view.max = vec2(200.0f, 20.0f);
    stats = render_measure(&queue, view, offsets, counts, 4u);
    CHECK(stats.submitted_sprites == 6u && stats.culled_sprites == 1u);
    CHECK(stats.draw_calls == 2u && counts[0] == 3u && counts[1] == 3u);
    CHECK(offsets[0] == 0u && offsets[1] == 3u);
    CHECK(queue.count == 7u);
    arena_free(&arena);
    return 0;
}

static int test_camera(void)
{
    Camera2D camera;
    Camera2D twin;
    Vector2 point;
    Vector2 unchanged;
    camera_init(&camera, vec2(50.0f, 50.0f), vec2(100.0f, 100.0f),
                vec2(0.0f, 0.0f), vec2(1000.0f, 800.0f));
    point = camera_clamp_position(&camera, vec2(-100.0f, 9000.0f));
    CHECK(point.x == 50.0f && point.y == 750.0f);
    point = camera_clamp_position(&camera, vec2(9000.0f, -100.0f));
    CHECK(point.x == 950.0f && point.y == 50.0f);
    camera_init(&camera, vec2(0.0f, 0.0f), vec2(100.0f, 100.0f),
                vec2(0.0f, 0.0f), vec2(50.0f, 60.0f));
    point = camera_clamp_position(&camera, vec2(10.0f, 10.0f));
    CHECK(point.x == 25.0f && point.y == 30.0f);

    camera_init(&camera, vec2(100.0f, 100.0f), vec2(100.0f, 100.0f),
                vec2(0.0f, 0.0f), vec2(1000.0f, 1000.0f));
    camera.smoothing = 0.0f;
    camera_set_deadzone(&camera, vec2(20.0f, 20.0f));
    camera_update(&camera, vec2(105.0f, 105.0f), 1.0f / 60.0f);
    CHECK(camera.position.x == 100.0f && camera.position.y == 100.0f);
    camera_update(&camera, vec2(120.0f, 120.0f), 1.0f / 60.0f);
    CHECK(camera.position.x == 110.0f && camera.position.y == 110.0f);
    twin = camera;
    camera_shake(&camera, 4.0f, 1234u);
    camera_shake(&twin, 4.0f, 1234u);
    camera_update(&camera, camera.position, 1.0f / 60.0f);
    camera_update(&twin, twin.position, 1.0f / 60.0f);
    CHECK(camera.shake_offset.x == twin.shake_offset.x);
    CHECK(camera.shake_offset.y == twin.shake_offset.y);
    CHECK(camera.shake_offset.x != 0.0f || camera.shake_offset.y != 0.0f);
    unchanged = vec2(200.0f, 200.0f);
    point = camera_parallax(&camera, unchanged, vec2(0.5f, 0.25f));
    CHECK(near_float(point.x, 200.0f - camera_render_position(&camera).x * 0.5f));
    CHECK(unchanged.x == 200.0f && unchanged.y == 200.0f);
    point = camera_screen_to_world(&camera, vec2(50.0f, 50.0f));
    CHECK(point.x == camera_render_position(&camera).x);
    CHECK(point.y == camera_render_position(&camera).y);
    point = camera_screen_to_world(&camera, vec2(0.0f, 0.0f));
    CHECK(near_float(point.x, camera_render_position(&camera).x - 50.0f));
    return 0;
}

static int write_audio_asset(const char *path)
{
    FILE *file = fopen(path, "wb");
    const unsigned char bytes[4] = {'R', 'I', 'F', 'F'};
    if (file == NULL) return 0;
    if (fwrite(bytes, 1u, sizeof(bytes), file) != sizeof(bytes)) {
        fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

static int test_audio(void)
{
    const char *path = "test_mixer_audio.wav";
    Arena arena;
    AssetRegistry assets;
    AudioMixer mixer;
    AssetHandle handle;
    AudioPcm mono;
    AudioPcm stereo;
    int16_t mono_samples[4] = {1000, -1000, 2000, -2000};
    int16_t stereo_samples[2] = {1000, -1000};
    int16_t loud_samples[1] = {30000};
    int16_t output[24];
    CHECK(write_audio_asset(path));
    CHECK(arena_init(&arena, 131072u) == ENGINE_STATUS_OK);
    CHECK(asset_registry_init(&assets, &arena, 4u) == ENGINE_STATUS_OK);
    CHECK(audio_mixer_init(&mixer, &arena, 4u) == ENGINE_STATUS_OK);
    handle = asset_acquire(&assets, ASSET_TYPE_AUDIO, path);
    CHECK(handle != ASSET_INVALID_HANDLE);
    mono.channels = 1u;
    mono.sample_rate = 48000u;
    mono.frame_count = 4u;
    mono.samples = mono_samples;
    stereo.channels = 2u;
    stereo.sample_rate = 48000u;
    stereo.frame_count = 1u;
    stereo.samples = stereo_samples;
    CHECK(audio_play(&mixer, AUDIO_GROUP_SFX, &assets, handle, mono, 0) == ENGINE_STATUS_OK);
    audio_mix(&mixer, &assets, output, 2u, 2u);
    CHECK(output[0] == 1000 && output[1] == 1000 && output[2] == -1000 && output[3] == -1000);
    CHECK(mixer.voices[0].cursor == 2u && mixer.voices[0].active);
    CHECK(audio_set_volume(&mixer, AUDIO_GROUP_SFX, 0.5f) == ENGINE_STATUS_OK);
    audio_set_master_volume(&mixer, 0.5f);
    audio_mix(&mixer, &assets, output, 2u, 2u);
    CHECK(output[0] == 500 && output[2] == -500 && !mixer.voices[0].active);
    CHECK(audio_set_volume(&mixer, AUDIO_GROUP_SFX, 1.0f) == ENGINE_STATUS_OK);
    audio_set_master_volume(&mixer, 1.0f);
    CHECK(audio_play(&mixer, AUDIO_GROUP_MUSIC, &assets, handle, mono, 1) == ENGINE_STATUS_OK);
    audio_mix(&mixer, &assets, output, 6u, 1u);
    CHECK(output[0] == 1000 && output[4] == 1000 && output[5] == -1000);
    CHECK(mixer.voices[0].active && mixer.voices[0].cursor == 2u);
    audio_stop_group(&mixer, AUDIO_GROUP_MUSIC);
    CHECK(!mixer.voices[0].active);

    CHECK(audio_play(&mixer, AUDIO_GROUP_SFX, &assets, handle, stereo, 0) == ENGINE_STATUS_OK);
    audio_mix(&mixer, &assets, output, 1u, 1u);
    CHECK(output[0] == 0 && !mixer.voices[0].active);
    mono.samples = loud_samples;
    mono.frame_count = 1u;
    CHECK(audio_play(&mixer, AUDIO_GROUP_SFX, &assets, handle, mono, 0) == ENGINE_STATUS_OK);
    CHECK(audio_play(&mixer, AUDIO_GROUP_SFX, &assets, handle, mono, 0) == ENGINE_STATUS_OK);
    audio_mix(&mixer, &assets, output, 1u, 1u);
    CHECK(output[0] == INT16_MAX);
    CHECK(audio_play(&mixer, AUDIO_GROUP_UI, &assets, handle, mono, 1) == ENGINE_STATUS_OK);
    audio_stop_scene(&mixer);
    audio_mix(&mixer, &assets, output, 2u, 1u);
    CHECK(output[0] == 0 && output[1] == 0 && !mixer.voices[0].active);
    CHECK(asset_release(&assets, handle) == ENGINE_STATUS_OK);
    CHECK(audio_play(&mixer, AUDIO_GROUP_SFX, &assets, handle, mono, 0) ==
          ENGINE_STATUS_INVALID_ARGUMENT);
    CHECK(audio_set_volume(&mixer, AUDIO_GROUP_COUNT, 1.0f) == ENGINE_STATUS_INVALID_ARGUMENT);
    remove(path);
    arena_free(&arena);
    return 0;
}

static int test_stale_active_audio(void)
{
    const char *path = "test_stale_audio.wav";
    Arena arena;
    AssetRegistry assets;
    AudioMixer mixer;
    AssetHandle handle;
    AudioPcm pcm;
    int16_t samples[1] = {1000};
    int16_t output[1] = {1};
    CHECK(write_audio_asset(path));
    CHECK(arena_init(&arena, 65536u) == ENGINE_STATUS_OK);
    CHECK(asset_registry_init(&assets, &arena, 2u) == ENGINE_STATUS_OK);
    CHECK(audio_mixer_init(&mixer, &arena, 1u) == ENGINE_STATUS_OK);
    handle = asset_acquire(&assets, ASSET_TYPE_AUDIO, path);
    pcm.channels = 1u;
    pcm.sample_rate = 48000u;
    pcm.frame_count = 1u;
    pcm.samples = samples;
    CHECK(audio_play(&mixer, AUDIO_GROUP_SFX, &assets, handle, pcm, 1) == ENGINE_STATUS_OK);
    CHECK(asset_release(&assets, handle) == ENGINE_STATUS_OK);
    audio_mix(&mixer, &assets, output, 1u, 1u);
    CHECK(output[0] == 0 && !mixer.voices[0].active);
    remove(path);
    arena_free(&arena);
    return 0;
}

int main(void)
{
    CHECK(test_render_order_interpolation_and_batching() == 0);
    CHECK(test_camera() == 0);
    CHECK(test_audio() == 0);
    CHECK(test_stale_active_audio() == 0);
    puts("render/audio headless tests passed");
    return 0;
}
