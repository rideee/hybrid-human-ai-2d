/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_ANIMATION_H
#define ENGINE_ANIMATION_H

#include "engine/ecs.h"
#include "engine/events.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

typedef enum AnimationMode {
    ANIMATION_LOOP = 1,
    ANIMATION_ONCE = 2,
    ANIMATION_PING_PONG = 3
} AnimationMode;

typedef struct AnimationFrame {
    uint32_t sprite_index;
    uint16_t duration_ticks;
    uint8_t emits_event;
} AnimationFrame;

typedef struct AnimationClip {
    const AnimationFrame *frames;
    uint32_t frame_count;
    AnimationMode mode;
} AnimationClip;

typedef struct AnimationState {
    const AnimationClip *clip;
    uint32_t state_id;
} AnimationState;

typedef struct AnimationController {
    const AnimationState *states;
    uint32_t state_count;
    uint32_t current_state;
    uint32_t frame_index;
    uint16_t elapsed_ticks;
    int8_t direction;
    uint8_t playing;
    uint8_t finished;
    uint8_t frame_entered;
} AnimationController;

EngineStatus ENGINE_CALL animation_init(AnimationController *controller,
                                        const AnimationState *states,
                                        uint32_t state_count,
                                        uint32_t initial_state);
/* A state change restarts its clip deterministically; requesting the current state is a no-op. */
EngineStatus ENGINE_CALL animation_request_state(AnimationController *controller,
                                                 uint32_t state_id);
const AnimationFrame *ENGINE_CALL animation_current_frame(
    const AnimationController *controller);
/* Advances exactly one fixed tick and emits marked-frame events on frame entry only. */
EngineStatus ENGINE_CALL animation_update(AnimationController *controller,
                                          EventQueue *events,
                                          uint64_t tick,
                                          Entity entity);
void ENGINE_CALL animation_restart(AnimationController *controller);

#endif /* ENGINE_ANIMATION_H */
