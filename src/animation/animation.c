/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/animation.h"

#include <string.h>

static const AnimationState *animation_find_state(const AnimationController *controller,
                                                  uint32_t state_id)
{
    uint32_t i;
    for (i = 0u; i < controller->state_count; ++i) {
        if (controller->states[i].state_id == state_id) {
            return &controller->states[i];
        }
    }
    return NULL;
}

static int animation_valid_clip(const AnimationClip *clip)
{
    uint32_t i;
    if (clip == NULL || clip->frames == NULL || clip->frame_count == 0u ||
        (clip->mode != ANIMATION_LOOP && clip->mode != ANIMATION_ONCE &&
         clip->mode != ANIMATION_PING_PONG)) {
        return 0;
    }
    for (i = 0u; i < clip->frame_count; ++i) {
        if (clip->frames[i].duration_ticks == 0u) {
            return 0;
        }
    }
    return 1;
}

EngineStatus ENGINE_CALL animation_init(AnimationController *controller,
                                        const AnimationState *states,
                                        uint32_t state_count,
                                        uint32_t initial_state)
{
    if (controller == NULL || states == NULL || state_count == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(controller, 0, sizeof(*controller));
    controller->states = states;
    controller->state_count = state_count;
    return animation_request_state(controller, initial_state);
}

EngineStatus ENGINE_CALL animation_request_state(AnimationController *controller,
                                                 uint32_t state_id)
{
    const AnimationState *state;
    if (controller == NULL || controller->states == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    state = animation_find_state(controller, state_id);
    if (state == NULL || !animation_valid_clip(state->clip)) {
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    if (controller->playing != 0u && controller->current_state == state_id) {
        return ENGINE_STATUS_OK;
    }
    controller->current_state = state_id;
    controller->frame_index = 0u;
    controller->elapsed_ticks = 0u;
    controller->direction = 1;
    controller->playing = 1u;
    controller->finished = 0u;
    controller->frame_entered = 0u;
    return ENGINE_STATUS_OK;
}

const AnimationFrame *ENGINE_CALL animation_current_frame(
    const AnimationController *controller)
{
    const AnimationState *state;
    if (controller == NULL || controller->playing == 0u) {
        return NULL;
    }
    state = animation_find_state(controller, controller->current_state);
    if (state == NULL || controller->frame_index >= state->clip->frame_count) {
        return NULL;
    }
    return &state->clip->frames[controller->frame_index];
}

void ENGINE_CALL animation_restart(AnimationController *controller)
{
    if (controller != NULL) {
        controller->frame_index = 0u;
        controller->elapsed_ticks = 0u;
        controller->direction = 1;
        controller->playing = 1u;
        controller->finished = 0u;
        controller->frame_entered = 0u;
    }
}

static void animation_advance_frame(AnimationController *controller,
                                    const AnimationClip *clip)
{
    controller->elapsed_ticks = 0u;
    controller->frame_entered = 0u;
    if (clip->mode == ANIMATION_ONCE) {
        if (controller->frame_index + 1u >= clip->frame_count) {
            controller->playing = 0u;
            controller->finished = 1u;
            return;
        }
        controller->frame_index += 1u;
        return;
    }
    if (clip->mode == ANIMATION_LOOP) {
        controller->frame_index = (controller->frame_index + 1u) % clip->frame_count;
        return;
    }
    if (clip->frame_count == 1u) {
        return;
    }
    if (controller->direction > 0) {
        if (controller->frame_index + 1u >= clip->frame_count) {
            controller->direction = -1;
            controller->frame_index -= 1u;
        } else {
            controller->frame_index += 1u;
        }
    } else {
        if (controller->frame_index == 0u) {
            controller->direction = 1;
            controller->frame_index = 1u;
        } else {
            controller->frame_index -= 1u;
        }
    }
}

EngineStatus ENGINE_CALL animation_update(AnimationController *controller,
                                          EventQueue *events,
                                          uint64_t tick,
                                          Entity entity)
{
    const AnimationState *state;
    const AnimationFrame *frame;
    EngineStatus status;
    if (controller == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (controller->playing == 0u) {
        return ENGINE_STATUS_OK;
    }
    state = animation_find_state(controller, controller->current_state);
    if (state == NULL || !animation_valid_clip(state->clip)) {
        return ENGINE_STATUS_INVALID_STATE;
    }
    frame = &state->clip->frames[controller->frame_index];
    if (controller->frame_entered == 0u) {
        if (frame->emits_event != 0u) {
            status = event_publish(events, ENGINE_EVENT_ON_ANIM_FRAME, tick,
                                   entity, ECS_INVALID_ENTITY,
                                   (int32_t)frame->sprite_index,
                                   controller->frame_index);
            if (status != ENGINE_STATUS_OK) {
                return status;
            }
        }
        controller->frame_entered = 1u;
    }
    controller->elapsed_ticks += 1u;
    if (controller->elapsed_ticks >= frame->duration_ticks) {
        animation_advance_frame(controller, state->clip);
    }
    return ENGINE_STATUS_OK;
}
