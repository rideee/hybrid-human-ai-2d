/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_INPUT_H
#define ENGINE_INPUT_H

#include "engine/arena.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

#define INPUT_MAX_ACTIONS 64u
#define INPUT_MAX_KEYS 256u
#define INPUT_MAX_GAMEPAD_BUTTONS 32u
#define INPUT_MAX_BINDINGS_PER_ACTION 4u
#define INPUT_NO_BINDING (-1)

typedef enum InputDevice {
    INPUT_DEVICE_KEYBOARD = 1,
    INPUT_DEVICE_GAMEPAD = 2
} InputDevice;

typedef struct InputBinding {
    int16_t control;
    uint8_t device;
} InputBinding;

typedef struct InputAction {
    InputBinding bindings[INPUT_MAX_BINDINGS_PER_ACTION];
    uint8_t binding_count;
    uint8_t buffer_duration;
    uint8_t coyote_duration;
} InputAction;

typedef struct InputActionMap {
    InputAction actions[INPUT_MAX_ACTIONS];
} InputActionMap;

typedef struct InputPhysicalState {
    uint8_t keys[INPUT_MAX_KEYS];
    uint8_t gamepad_buttons[INPUT_MAX_GAMEPAD_BUTTONS];
} InputPhysicalState;

typedef struct InputState {
    InputActionMap map;
    InputPhysicalState current;
    InputPhysicalState previous;
    uint8_t down[INPUT_MAX_ACTIONS];
    uint8_t pressed[INPUT_MAX_ACTIONS];
    uint8_t released[INPUT_MAX_ACTIONS];
    uint8_t buffered[INPUT_MAX_ACTIONS];
    uint8_t coyote[INPUT_MAX_ACTIONS];
    uint64_t tick;
} InputState;

typedef struct InputScript {
    InputPhysicalState *frames;
    uint32_t capacity;
    uint32_t count;
    uint32_t cursor;
} InputScript;

void ENGINE_CALL input_action_map_clear(InputActionMap *map);
EngineStatus ENGINE_CALL input_bind(InputActionMap *map,
                                   uint32_t action,
                                   InputDevice device,
                                   int32_t control);
EngineStatus ENGINE_CALL input_configure_timing(InputActionMap *map,
                                                uint32_t action,
                                                uint8_t buffer_ticks,
                                                uint8_t coyote_ticks);

void ENGINE_CALL input_init(InputState *input, const InputActionMap *map);
/* Call once per simulation tick. Buffers age before new presses are inserted. */
EngineStatus ENGINE_CALL input_update(InputState *input, const InputPhysicalState *physical);
int ENGINE_CALL input_action_down(const InputState *input, uint32_t action);
int ENGINE_CALL input_action_pressed(const InputState *input, uint32_t action);
int ENGINE_CALL input_action_released(const InputState *input, uint32_t action);
uint8_t ENGINE_CALL input_buffer_remaining(const InputState *input, uint32_t action);
void ENGINE_CALL input_consume_buffer(InputState *input, uint32_t action);
/* Refresh coyote time while grounded; otherwise it decreases once per tick. */
EngineStatus ENGINE_CALL input_update_coyote(InputState *input,
                                             uint32_t action,
                                             int grounded);
int ENGINE_CALL input_can_use_coyote(const InputState *input, uint32_t action);

EngineStatus ENGINE_CALL input_script_init(InputScript *script,
                                          Arena *arena,
                                          uint32_t frame_capacity);
void ENGINE_CALL input_script_rewind(InputScript *script);
EngineStatus ENGINE_CALL input_script_record(InputScript *script,
                                             const InputPhysicalState *physical);
/* Playback is sequential: one recorded physical state per simulation tick. */
EngineStatus ENGINE_CALL input_script_playback(InputScript *script,
                                               InputPhysicalState *physical);

#endif /* ENGINE_INPUT_H */
