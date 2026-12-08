/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "demo.h"

#include "engine/animation.h"
#include "engine/asset_pack.h"
#include "engine/audio.h"
#include "engine/diagnostics.h"
#include "engine/events.h"
#include "engine/input.h"
#include "engine/physics.h"
#include "engine/render.h"
#include "engine/save.h"

#include <string.h>
#include <time.h>
#include <stdio.h>

#define DEMO_TICKS 180u
#define DEMO_COMPONENT_BODY 1u

typedef struct DemoDynamicState {
    float x;
    float y;
    uint64_t gate_flags[4];
    uint64_t ticks;
} DemoDynamicState;

typedef struct DemoContext {
    Arena arena;
    Arena scratch;
    AssetPack pack;
    AssetRegistry assets;
    Tilemap map;
    Ecs ecs;
    Entity player;
    InputState input;
    AnimationController animation;
    EventQueue events;
    WorldFlags flags;
    RenderQueue render;
    AudioMixer audio;
    Diagnostics diagnostics;
    Aabb body;
    AssetHandle texture;
    AssetHandle sound;
    size_t map_size;
    size_t scratch_peak;
    uint32_t animation_events;
    uint32_t trigger_events;
} DemoContext;

static double demo_time(void *user_data)
{
    (void)user_data;
    return (double)clock() / (double)CLOCKS_PER_SEC;
}

static EngineStatus demo_init(DemoContext *demo, const char *pack_path)
{
    static const AnimationFrame walk_frames[] = {{0u, 6u, 0u}, {1u, 6u, 1u}};
    static const AnimationFrame gate_frames[] = {{2u, 8u, 1u}, {3u, 8u, 0u}};
    static const AnimationClip clips[] = {
        {walk_frames, 2u, ANIMATION_LOOP}, {gate_frames, 2u, ANIMATION_ONCE}
    };
    static const AnimationState states[] = {{&clips[0], 0u}, {&clips[1], 1u}};
    InputActionMap input_map;
    size_t size;
    const char *json;
    Aabb initial = {{1.2f, 3.2f}, {1.8f, 4.0f}};
    memset(demo, 0, sizeof(*demo));
    if (arena_init(&demo->arena, 2u * 1024u * 1024u) != ENGINE_STATUS_OK ||
        arena_init(&demo->scratch, 128u * 1024u) != ENGINE_STATUS_OK) return ENGINE_STATUS_OUT_OF_MEMORY;
    diag_init(&demo->diagnostics, demo_time, NULL);
    if (asset_pack_load(pack_path, &demo->arena, &demo->pack) != ENGINE_STATUS_OK ||
        asset_registry_init(&demo->assets, &demo->arena, 16u) != ENGINE_STATUS_OK) return ENGINE_STATUS_FAILURE;
    {
        AssetHandle map_asset = asset_acquire_packed(&demo->assets, &demo->pack, ASSET_TYPE_JSON, "maps/demo.json");
        json = (const char *)asset_data(&demo->assets, map_asset, &size);
        if (json == NULL || tilemap_load_json(&demo->map, &demo->arena, json, size) != ENGINE_STATUS_OK)
            return ENGINE_STATUS_VALIDATION_ERROR;
        TilePoint start = {1, 3}, exit_point = {6, 3};
        if (tilemap_validate_exit(&demo->map, &demo->scratch, start, exit_point) != ENGINE_STATUS_OK)
            return ENGINE_STATUS_VALIDATION_ERROR;
        demo->map_size = size;
    }
    demo->texture = asset_acquire_packed(&demo->assets, &demo->pack, ASSET_TYPE_TEXTURE, "sprites/player.rgba");
    demo->sound = asset_acquire_packed(&demo->assets, &demo->pack, ASSET_TYPE_AUDIO, "audio/gate.pcm");
    if (demo->texture == 0u || demo->sound == 0u || ecs_init(&demo->ecs, &demo->arena, 8u, 2u) != ENGINE_STATUS_OK ||
        ecs_register_component(&demo->ecs, DEMO_COMPONENT_BODY, sizeof(Aabb), _Alignof(Aabb)) != ENGINE_STATUS_OK)
        return ENGINE_STATUS_FAILURE;
    demo->player = ecs_create_entity(&demo->ecs);
    demo->body = initial;
    if (demo->player == 0u || ecs_add_component(&demo->ecs, demo->player, DEMO_COMPONENT_BODY, &demo->body) != ENGINE_STATUS_OK)
        return ENGINE_STATUS_FAILURE;
    input_action_map_clear(&input_map);
    if (input_bind(&input_map, 0u, INPUT_DEVICE_KEYBOARD, 39) != ENGINE_STATUS_OK) return ENGINE_STATUS_FAILURE;
    input_init(&demo->input, &input_map);
    if (animation_init(&demo->animation, states, 2u, 0u) != ENGINE_STATUS_OK ||
        event_queue_init(&demo->events, &demo->scratch, 32u) != ENGINE_STATUS_OK ||
        render_queue_init(&demo->render, &demo->arena, 32u) != ENGINE_STATUS_OK ||
        audio_mixer_init(&demo->audio, &demo->arena, 4u) != ENGINE_STATUS_OK) return ENGINE_STATUS_FAILURE;
    world_flags_clear(&demo->flags);
    return ENGINE_STATUS_OK;
}

static EngineStatus demo_tick(DemoContext *demo, uint64_t tick)
{
    InputPhysicalState physical;
    PhysicsMoveResult moved;
    Vector2 delta = {0.05f, 0.12f};
    RenderSprite sprite;
    Aabb *component;
    const EngineEvent *event;
    uint32_t batches[8], counts[8];
    RenderStats stats;
    DiagScope scope;
    memset(&physical, 0, sizeof(physical));
    physical.keys[39] = tick < 155u ? 1u : 0u;
    scope = diag_scope_begin(&demo->diagnostics, DIAG_SECTION_INPUT);
    if (input_update(&demo->input, &physical) != ENGINE_STATUS_OK) return ENGINE_STATUS_FAILURE;
    diag_scope_end(&scope);
    scope = diag_scope_begin(&demo->diagnostics, DIAG_SECTION_PHYSICS);
    if (!input_action_down(&demo->input, 0u)) delta.x = 0.0f;
    if (physics_move_aabb(&demo->map, demo->body, delta, demo->body.max.y, &moved) != ENGINE_STATUS_OK)
        return ENGINE_STATUS_FAILURE;
    demo->body = moved.box;
    component = (Aabb *)ecs_get_component(&demo->ecs, demo->player, DEMO_COMPONENT_BODY);
    if (component == NULL) return ENGINE_STATUS_FAILURE;
    *component = demo->body;
    diag_scope_end(&scope);
    scope = diag_scope_begin(&demo->diagnostics, DIAG_SECTION_SYSTEMS);
    if (animation_update(&demo->animation, &demo->events, tick, demo->player) != ENGINE_STATUS_OK)
        return ENGINE_STATUS_FAILURE;
    if (demo->body.min.x >= 6.0f && !world_flags_get(&demo->flags, 0u)) {
        if (world_flags_set(&demo->flags, 0u, 1) != ENGINE_STATUS_OK ||
            event_publish(&demo->events, ENGINE_EVENT_TRIGGER, tick, demo->player, 0u, 1, 0u) != ENGINE_STATUS_OK ||
            animation_request_state(&demo->animation, 1u) != ENGINE_STATUS_OK) return ENGINE_STATUS_FAILURE;
    }
    while ((event = event_consume(&demo->events)) != NULL) {
        if (event->type == ENGINE_EVENT_ON_ANIM_FRAME) ++demo->animation_events;
        if (event->type == ENGINE_EVENT_TRIGGER) ++demo->trigger_events;
    }
    diag_scope_end(&scope);
    scope = diag_scope_begin(&demo->diagnostics, DIAG_SECTION_RENDER);
    memset(&sprite, 0, sizeof(sprite));
    sprite.texture = demo->texture; sprite.position.x = demo->body.min.x; sprite.position.y = demo->body.min.y;
    sprite.previous_position = sprite.position; sprite.size.x = 0.6f; sprite.size.y = 0.8f;
    render_queue_clear(&demo->render);
    if (render_queue_push(&demo->render, &sprite) != ENGINE_STATUS_OK ||
        render_queue_finish(&demo->render, 0.0f) != ENGINE_STATUS_OK) return ENGINE_STATUS_FAILURE;
    {
        Aabb view = {{0.0f, 0.0f}, {12.0f, 5.0f}};
        stats = render_measure(&demo->render, view, batches, counts, 8u);
    }
    diag_scope_end(&scope);
    if (stats.draw_calls != 1u) return ENGINE_STATUS_FAILURE;
    if (demo->trigger_events == 1u && demo->audio.voices[0].active == 0u) {
        AudioPcm pcm;
        pcm.channels = 1u; pcm.sample_rate = 8000u; pcm.frame_count = 4u;
        pcm.samples = (const int16_t *)asset_data(&demo->assets, demo->sound, NULL);
        if (audio_play(&demo->audio, AUDIO_GROUP_SFX, &demo->assets, demo->sound, pcm, 0) != ENGINE_STATUS_OK)
            return ENGINE_STATUS_FAILURE;
    }
    {
        int16_t mixed[32];
        audio_mix(&demo->audio, &demo->assets, mixed, 16u, 2u);
    }
    if (arena_used(&demo->scratch) > demo->scratch_peak) demo->scratch_peak = arena_used(&demo->scratch);
    return ENGINE_STATUS_OK;
}

static EngineStatus demo_save_round_trip(DemoContext *demo, const char *save_path, int *verified)
{
    DemoDynamicState state, restored;
    SaveData save, loaded;
    EngineStatus status;
    state.x = demo->body.min.x; state.y = demo->body.min.y;
    memcpy(state.gate_flags, demo->flags.bits, sizeof(state.gate_flags)); state.ticks = DEMO_TICKS;
    save.schema_version = 1u; save.data = &state; save.size = sizeof(state);
    if (save_write_file(save_path, &save) != ENGINE_STATUS_OK) { fprintf(stderr, "demo save write failed\n"); return ENGINE_STATUS_FAILURE; }
    memset(&state, 0, sizeof(state));
    status = save_read_file(save_path, 1u, NULL, 0u, &demo->scratch, &loaded);
    if (status != ENGINE_STATUS_OK || loaded.size != sizeof(restored)) { fprintf(stderr, "demo save read failed: %d size=%llu expected=%llu\n", (int)status, (unsigned long long)loaded.size, (unsigned long long)sizeof(restored)); return ENGINE_STATUS_FAILURE; }
    memcpy(&restored, loaded.data, sizeof(restored));
    *verified = restored.x == demo->body.min.x && restored.y == demo->body.min.y &&
                restored.ticks == DEMO_TICKS && memcmp(restored.gate_flags, demo->flags.bits, sizeof(state.gate_flags)) == 0;
    fprintf(stderr, "demo restored x=%.9g/%.9g y=%.9g/%.9g ticks=%llu flags=%llu/%llu\n",
            (double)restored.x, (double)demo->body.min.x, (double)restored.y, (double)demo->body.min.y,
            (unsigned long long)restored.ticks, (unsigned long long)restored.gate_flags[0],
            (unsigned long long)demo->flags.bits[0]);
    return *verified ? ENGINE_STATUS_OK : ENGINE_STATUS_VALIDATION_ERROR;
}

EngineStatus game_demo_run(const char *pack_path, const char *save_path, GameDemoReport *report)
{
    DemoContext demo;
    uint64_t tick;
    EngineStatus status;
    if (pack_path == NULL || save_path == NULL || report == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    memset(report, 0, sizeof(*report));
    status = demo_init(&demo, pack_path);
    if (status != ENGINE_STATUS_OK) { arena_free(&demo.scratch); arena_free(&demo.arena); return status; }
    for (tick = 0u; tick < DEMO_TICKS; ++tick) {
        status = demo_tick(&demo, tick);
        if (status != ENGINE_STATUS_OK) { fprintf(stderr, "demo tick %llu failed: %d\n", (unsigned long long)tick, (int)status); break; }
    }
    if (status == ENGINE_STATUS_OK) status = demo_save_round_trip(&demo, save_path, &report->save_load_verified);
    report->ticks = tick; report->persistent_bytes = arena_used(&demo.arena);
    report->scratch_peak_bytes = demo.scratch_peak;
    report->draw_calls = 1u; report->animation_events = demo.animation_events;
    report->input_seconds = diag_stats(&demo.diagnostics, DIAG_SECTION_INPUT)->total_seconds;
    report->physics_seconds = diag_stats(&demo.diagnostics, DIAG_SECTION_PHYSICS)->total_seconds;
    report->systems_seconds = diag_stats(&demo.diagnostics, DIAG_SECTION_SYSTEMS)->total_seconds;
    report->render_seconds = diag_stats(&demo.diagnostics, DIAG_SECTION_RENDER)->total_seconds;
    report->trigger_events = demo.trigger_events;
    report->completed = status == ENGINE_STATUS_OK && report->save_load_verified && world_flags_get(&demo.flags, 0u) &&
                        demo.animation.finished && demo.trigger_events == 1u && demo.animation_events > 0u && demo.map_size > 0u;
    arena_free(&demo.scratch); arena_free(&demo.arena);
    return report->completed ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
}
