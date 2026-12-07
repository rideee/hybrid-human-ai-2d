/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/input.h"

#include <string.h>

static int input_control_down(const InputPhysicalState *state,
                              const InputBinding *binding)
{
    if (binding->device == INPUT_DEVICE_KEYBOARD && binding->control >= 0 &&
        (int32_t)binding->control < (int32_t)INPUT_MAX_KEYS) {
        return state->keys[binding->control] != 0u;
    }
    if (binding->device == INPUT_DEVICE_GAMEPAD && binding->control >= 0 &&
        (int32_t)binding->control < (int32_t)INPUT_MAX_GAMEPAD_BUTTONS) {
        return state->gamepad_buttons[binding->control] != 0u;
    }
    return 0;
}

void ENGINE_CALL input_action_map_clear(InputActionMap *map)
{
    if (map != NULL) {
        memset(map, 0, sizeof(*map));
    }
}

EngineStatus ENGINE_CALL input_bind(InputActionMap *map,
                                   uint32_t action,
                                   InputDevice device,
                                   int32_t control)
{
    InputAction *entry;
    InputBinding *binding;
    if (map == NULL || action >= INPUT_MAX_ACTIONS || control < 0 ||
        (device == INPUT_DEVICE_KEYBOARD && control >= (int32_t)INPUT_MAX_KEYS) ||
        (device == INPUT_DEVICE_GAMEPAD && control >= (int32_t)INPUT_MAX_GAMEPAD_BUTTONS) ||
        (device != INPUT_DEVICE_KEYBOARD && device != INPUT_DEVICE_GAMEPAD)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    entry = &map->actions[action];
    if (entry->binding_count >= INPUT_MAX_BINDINGS_PER_ACTION) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    binding = &entry->bindings[entry->binding_count++];
    binding->device = (uint8_t)device;
    binding->control = (int16_t)control;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL input_configure_timing(InputActionMap *map,
                                                uint32_t action,
                                                uint8_t buffer_ticks,
                                                uint8_t coyote_ticks)
{
    if (map == NULL || action >= INPUT_MAX_ACTIONS) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    map->actions[action].buffer_duration = buffer_ticks;
    map->actions[action].coyote_duration = coyote_ticks;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL input_init(InputState *input, const InputActionMap *map)
{
    if (input != NULL) {
        memset(input, 0, sizeof(*input));
        if (map != NULL) {
            input->map = *map;
        }
    }
}

EngineStatus ENGINE_CALL input_update(InputState *input, const InputPhysicalState *physical)
{
    uint32_t action;
    if (input == NULL || physical == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    input->previous = input->current;
    input->current = *physical;
    for (action = 0u; action < INPUT_MAX_ACTIONS; ++action) {
        uint32_t binding;
        int down = 0;
        const InputAction *definition = &input->map.actions[action];
        if (input->buffered[action] > 0u) {
            input->buffered[action] -= 1u;
        }
        if (input->coyote[action] > 0u) {
            input->coyote[action] -= 1u;
        }
        for (binding = 0u; binding < definition->binding_count; ++binding) {
            if (input_control_down(physical, &definition->bindings[binding])) {
                down = 1;
                break;
            }
        }
        input->pressed[action] = (uint8_t)(down != 0 && input->down[action] == 0u);
        input->released[action] = (uint8_t)(down == 0 && input->down[action] != 0u);
        input->down[action] = (uint8_t)down;
        if (input->pressed[action] != 0u) {
            input->buffered[action] = definition->buffer_duration;
        }
    }
    input->tick += 1u;
    return ENGINE_STATUS_OK;
}

int ENGINE_CALL input_action_down(const InputState *input, uint32_t action)
{
    return input != NULL && action < INPUT_MAX_ACTIONS ? input->down[action] : 0;
}

int ENGINE_CALL input_action_pressed(const InputState *input, uint32_t action)
{
    return input != NULL && action < INPUT_MAX_ACTIONS ? input->pressed[action] : 0;
}

int ENGINE_CALL input_action_released(const InputState *input, uint32_t action)
{
    return input != NULL && action < INPUT_MAX_ACTIONS ? input->released[action] : 0;
}

uint8_t ENGINE_CALL input_buffer_remaining(const InputState *input, uint32_t action)
{
    return input != NULL && action < INPUT_MAX_ACTIONS ? input->buffered[action] : 0u;
}

void ENGINE_CALL input_consume_buffer(InputState *input, uint32_t action)
{
    if (input != NULL && action < INPUT_MAX_ACTIONS) {
        input->buffered[action] = 0u;
    }
}

EngineStatus ENGINE_CALL input_update_coyote(InputState *input,
                                             uint32_t action,
                                             int grounded)
{
    if (input == NULL || action >= INPUT_MAX_ACTIONS) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (grounded != 0) {
        input->coyote[action] = input->map.actions[action].coyote_duration;
    }
    return ENGINE_STATUS_OK;
}

int ENGINE_CALL input_can_use_coyote(const InputState *input, uint32_t action)
{
    return input != NULL && action < INPUT_MAX_ACTIONS ? input->coyote[action] : 0;
}

EngineStatus ENGINE_CALL input_script_init(InputScript *script,
                                          Arena *arena,
                                          uint32_t frame_capacity)
{
    if (script == NULL || arena == NULL || frame_capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(script, 0, sizeof(*script));
    script->frames = (InputPhysicalState *)arena_alloc(
        arena, sizeof(InputPhysicalState) * frame_capacity,
        _Alignof(InputPhysicalState));
    if (script->frames == NULL) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    script->capacity = frame_capacity;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL input_script_rewind(InputScript *script)
{
    if (script != NULL) {
        script->cursor = 0u;
    }
}

EngineStatus ENGINE_CALL input_script_record(InputScript *script,
                                             const InputPhysicalState *physical)
{
    if (script == NULL || physical == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (script->count >= script->capacity) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    script->frames[script->count++] = *physical;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL input_script_playback(InputScript *script,
                                               InputPhysicalState *physical)
{
    if (script == NULL || physical == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (script->cursor >= script->count) {
        return ENGINE_STATUS_INVALID_STATE;
    }
    *physical = script->frames[script->cursor++];
    return ENGINE_STATUS_OK;
}
