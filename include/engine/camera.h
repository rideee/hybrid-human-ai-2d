/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_CAMERA_H
#define ENGINE_CAMERA_H

#include "engine/reflection.h"
#include "engine/types.h"

typedef struct Camera2D {
    Vector2 position;
    Vector2 viewport;
    Vector2 world_min;
    Vector2 world_max;
    Vector2 deadzone;
    Vector2 shake_offset;
    float zoom;
    float smoothing;
    float shake_strength;
    uint32_t shake_state;
} Camera2D;

void ENGINE_CALL camera_init(Camera2D *camera,
                             Vector2 position,
                             Vector2 viewport,
                             Vector2 world_min,
                             Vector2 world_max);
void ENGINE_CALL camera_set_deadzone(Camera2D *camera, Vector2 deadzone);
void ENGINE_CALL camera_shake(Camera2D *camera, float strength, uint32_t seed);
void ENGINE_CALL camera_update(Camera2D *camera, Vector2 target, float delta_time);
Vector2 ENGINE_CALL camera_clamp_position(const Camera2D *camera, Vector2 position);
Vector2 ENGINE_CALL camera_render_position(const Camera2D *camera);
Vector2 ENGINE_CALL camera_parallax(const Camera2D *camera, Vector2 world, Vector2 factor);
Vector2 ENGINE_CALL camera_screen_to_world(const Camera2D *camera, Vector2 screen);

#endif /* ENGINE_CAMERA_H */
