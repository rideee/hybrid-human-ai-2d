/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/animation.h"
#include "engine/core.h"
#include "engine/events.h"
#include "engine/input.h"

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

static int test_events_and_flags(void)
{
    Arena arena;
    EventQueue queue;
    WorldFlags flags;
    const EngineEvent *event;
    CHECK(arena_init(&arena, 16384u) == ENGINE_STATUS_OK);
    CHECK(event_queue_init(&queue, &arena, 3u) == ENGINE_STATUS_OK);
    CHECK(event_publish(&queue, ENGINE_EVENT_TRIGGER, 4u, 10u, 20u, 7, 0u) ==
          ENGINE_STATUS_OK);
    CHECK(event_publish(&queue, ENGINE_EVENT_SWITCH, 4u, 11u, 21u, 1, 0u) ==
          ENGINE_STATUS_OK);
    CHECK(event_pending_count(&queue) == 2u);
    event = event_peek(&queue);
    CHECK(event != NULL && event->sequence == 0u && event->type == ENGINE_EVENT_TRIGGER);
    event = event_consume(&queue);
    CHECK(event != NULL && event->source == 10u && event->target == 20u);
    event = event_consume(&queue);
    CHECK(event != NULL && event->sequence == 1u && event->value == 1);
    CHECK(event_consume(&queue) == NULL && event_pending_count(&queue) == 0u);
    event_queue_clear(&queue);
    CHECK(event_publish(&queue, ENGINE_EVENT_DEATH, 5u, 30u, 0u, 0, 0u) ==
          ENGINE_STATUS_OK);
    CHECK(event_publish(&queue, ENGINE_EVENT_INTERACTION, 5u, 31u, 0u, 0, 0u) ==
          ENGINE_STATUS_OK);
    CHECK(event_publish(&queue, ENGINE_EVENT_USER, 5u, 32u, 0u, 0, 0u) ==
          ENGINE_STATUS_OK);
    CHECK(event_publish(&queue, ENGINE_EVENT_USER, 5u, 33u, 0u, 0, 0u) ==
          ENGINE_STATUS_OUT_OF_MEMORY);
    event_queue_clear(&queue);
    CHECK(queue.count == 0u && queue.next_sequence == 0u);

    world_flags_clear(&flags);
    CHECK(world_flags_set(&flags, 0u, 1) == ENGINE_STATUS_OK);
    CHECK(world_flags_set(&flags, 63u, 1) == ENGINE_STATUS_OK);
    CHECK(world_flags_set(&flags, 64u, 1) == ENGINE_STATUS_OK);
    CHECK(world_flags_set(&flags, 255u, 1) == ENGINE_STATUS_OK);
    CHECK(world_flags_get(&flags, 0u) && world_flags_get(&flags, 63u));
    CHECK(world_flags_get(&flags, 64u) && world_flags_get(&flags, 255u));
    CHECK(world_flags_toggle(&flags, 64u) == ENGINE_STATUS_OK);
    CHECK(!world_flags_get(&flags, 64u));
    CHECK(world_flags_set(&flags, 256u, 1) == ENGINE_STATUS_INVALID_ARGUMENT);
    world_flags_clear(&flags);
    CHECK(!world_flags_get(&flags, 0u) && !world_flags_get(&flags, 255u));
    arena_free(&arena);
    return 0;
}

static int test_input_buffer_and_coyote(void)
{
    InputActionMap map;
    InputState input;
    InputPhysicalState physical;
    input_action_map_clear(&map);
    memset(&physical, 0, sizeof(physical));
    CHECK(input_bind(&map, 2u, INPUT_DEVICE_KEYBOARD, 32) == ENGINE_STATUS_OK);
    CHECK(input_bind(&map, 2u, INPUT_DEVICE_GAMEPAD, 4) == ENGINE_STATUS_OK);
    CHECK(input_configure_timing(&map, 2u, 3u, 4u) == ENGINE_STATUS_OK);
    input_init(&input, &map);

    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(!input_action_down(&input, 2u));
    physical.keys[32] = 1u;
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(input_action_pressed(&input, 2u) && input_action_down(&input, 2u));
    CHECK(input_buffer_remaining(&input, 2u) == 3u);
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(!input_action_pressed(&input, 2u));
    CHECK(input_buffer_remaining(&input, 2u) == 2u);
    memset(&physical, 0, sizeof(physical));
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(input_action_released(&input, 2u));
    CHECK(input_buffer_remaining(&input, 2u) == 1u);
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(input_buffer_remaining(&input, 2u) == 0u);

    physical.gamepad_buttons[4] = 1u;
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(input_action_pressed(&input, 2u));
    input_consume_buffer(&input, 2u);
    CHECK(input_buffer_remaining(&input, 2u) == 0u);
    CHECK(input_update_coyote(&input, 2u, 1) == ENGINE_STATUS_OK);
    CHECK(input_can_use_coyote(&input, 2u) == 4);
    memset(&physical, 0, sizeof(physical));
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(input_can_use_coyote(&input, 2u) == 3);
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(input_can_use_coyote(&input, 2u) == 2);
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(input_update(&input, &physical) == ENGINE_STATUS_OK);
    CHECK(input_can_use_coyote(&input, 2u) == 0);
    return 0;
}

static uint32_t run_input_script(InputState *input, InputScript *script, int record,
                                 WorldFlags *flags, EventQueue *queue)
{
    InputPhysicalState physical;
    uint32_t jumps = 0u;
    uint32_t i;
    for (i = 0u; i < 6u; ++i) {
        memset(&physical, 0, sizeof(physical));
        if (i == 1u) {
            physical.keys[32] = 1u;
        } else if (i == 3u) {
            physical.gamepad_buttons[4] = 1u;
        }
        if (record != 0) {
            CHECK(input_script_record(script, &physical) == ENGINE_STATUS_OK);
        } else {
            CHECK(input_script_playback(script, &physical) == ENGINE_STATUS_OK);
        }
        CHECK(input_update(input, &physical) == ENGINE_STATUS_OK);
        if (input_action_pressed(input, 2u)) {
            jumps += 1u;
            CHECK(world_flags_set(flags, 20u + jumps, 1) == ENGINE_STATUS_OK);
            CHECK(event_publish(queue, ENGINE_EVENT_TRIGGER, i, 1u, 0u,
                                (int32_t)jumps, 0u) == ENGINE_STATUS_OK);
        }
    }
    return jumps;
}

static int test_script_replay_determinism(void)
{
    Arena arena;
    InputActionMap map;
    InputState first;
    InputState replay;
    InputScript script;
    WorldFlags first_flags;
    WorldFlags replay_flags;
    EventQueue first_events;
    EventQueue replay_events;
    uint32_t first_jumps;
    uint32_t replay_jumps;
    InputPhysicalState end_physical;
    memset(&end_physical, 0, sizeof(end_physical));
    CHECK(arena_init(&arena, 65536u) == ENGINE_STATUS_OK);
    CHECK(input_script_init(&script, &arena, 6u) == ENGINE_STATUS_OK);
    CHECK(event_queue_init(&first_events, &arena, 8u) == ENGINE_STATUS_OK);
    CHECK(event_queue_init(&replay_events, &arena, 8u) == ENGINE_STATUS_OK);
    input_action_map_clear(&map);
    CHECK(input_bind(&map, 2u, INPUT_DEVICE_KEYBOARD, 32) == ENGINE_STATUS_OK);
    CHECK(input_bind(&map, 2u, INPUT_DEVICE_GAMEPAD, 4) == ENGINE_STATUS_OK);
    input_init(&first, &map);
    input_init(&replay, &map);
    world_flags_clear(&first_flags);
    world_flags_clear(&replay_flags);
    first_jumps = run_input_script(&first, &script, 1, &first_flags, &first_events);
    input_script_rewind(&script);
    replay_jumps = run_input_script(&replay, &script, 0, &replay_flags, &replay_events);
    CHECK(first_jumps == 2u && replay_jumps == first_jumps);
    CHECK(memcmp(&first_flags, &replay_flags, sizeof(first_flags)) == 0);
    CHECK(first_events.count == replay_events.count);
    CHECK(memcmp(first_events.events, replay_events.events,
                 sizeof(EngineEvent) * first_events.count) == 0);
    CHECK(input_script_playback(&script, &end_physical) == ENGINE_STATUS_INVALID_STATE);
    arena_free(&arena);
    return 0;
}

static int test_animations(void)
{
    Arena arena;
    EventQueue queue;
    AnimationFrame once_frames[3];
    AnimationFrame ping_frames[3];
    AnimationClip once_clip;
    AnimationClip ping_clip;
    AnimationState states[2];
    AnimationController controller;
    uint32_t i;
    CHECK(arena_init(&arena, 16384u) == ENGINE_STATUS_OK);
    CHECK(event_queue_init(&queue, &arena, 32u) == ENGINE_STATUS_OK);
    memset(once_frames, 0, sizeof(once_frames));
    memset(ping_frames, 0, sizeof(ping_frames));
    for (i = 0u; i < 3u; ++i) {
        once_frames[i].sprite_index = i;
        once_frames[i].duration_ticks = 1u;
        ping_frames[i].sprite_index = 10u + i;
        ping_frames[i].duration_ticks = 1u;
    }
    once_frames[0].emits_event = 1u;
    once_frames[2].emits_event = 1u;
    once_clip.frames = once_frames;
    once_clip.frame_count = 3u;
    once_clip.mode = ANIMATION_ONCE;
    ping_clip.frames = ping_frames;
    ping_clip.frame_count = 3u;
    ping_clip.mode = ANIMATION_PING_PONG;
    states[0].state_id = 1u;
    states[0].clip = &once_clip;
    states[1].state_id = 2u;
    states[1].clip = &ping_clip;
    CHECK(animation_init(&controller, states, 2u, 1u) == ENGINE_STATUS_OK);
    CHECK(animation_update(&controller, &queue, 0u, 5u) == ENGINE_STATUS_OK);
    CHECK(queue.count == 1u && controller.frame_index == 1u);
    CHECK(animation_update(&controller, &queue, 1u, 5u) == ENGINE_STATUS_OK);
    CHECK(queue.count == 1u && controller.frame_index == 2u);
    CHECK(animation_update(&controller, &queue, 2u, 5u) == ENGINE_STATUS_OK);
    CHECK(queue.count == 2u && controller.finished != 0u && controller.playing == 0u);
    CHECK(animation_update(&controller, &queue, 3u, 5u) == ENGINE_STATUS_OK);
    CHECK(queue.count == 2u);
    CHECK(queue.events[0].frame == 0u && queue.events[1].frame == 2u);

    CHECK(animation_request_state(&controller, 2u) == ENGINE_STATUS_OK);
    for (i = 0u; i < 6u; ++i) {
        CHECK(animation_current_frame(&controller)->sprite_index == 10u + i % 3u ||
              i >= 3u);
        CHECK(animation_update(&controller, &queue, 4u + i, 5u) == ENGINE_STATUS_OK);
        if (i == 0u) CHECK(controller.frame_index == 1u);
        if (i == 1u) CHECK(controller.frame_index == 2u);
        if (i == 2u) CHECK(controller.frame_index == 1u && controller.direction == -1);
        if (i == 3u) CHECK(controller.frame_index == 0u);
        if (i == 4u) CHECK(controller.frame_index == 1u && controller.direction == 1);
    }
    CHECK(animation_request_state(&controller, 99u) == ENGINE_STATUS_VALIDATION_ERROR);
    ping_clip.mode = ANIMATION_LOOP;
    animation_restart(&controller);
    CHECK(animation_update(&controller, &queue, 20u, 5u) == ENGINE_STATUS_OK);
    CHECK(animation_update(&controller, &queue, 21u, 5u) == ENGINE_STATUS_OK);
    CHECK(animation_update(&controller, &queue, 22u, 5u) == ENGINE_STATUS_OK);
    CHECK(controller.frame_index == 0u && controller.direction == 1);
    arena_free(&arena);
    return 0;
}

int main(void)
{
    CHECK(test_events_and_flags() == 0);
    CHECK(test_input_buffer_and_coyote() == 0);
    CHECK(test_script_replay_determinism() == 0);
    CHECK(test_animations() == 0);
    puts("Gameplay headless tests passed.");
    return 0;
}
