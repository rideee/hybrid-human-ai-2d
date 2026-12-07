/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/camera.h"

#include <math.h>
#include <string.h>

static float camera_clamp_float(float value, float min_value, float max_value)
{
    return value < min_value ? min_value : value > max_value ? max_value : value;
}

void ENGINE_CALL camera_init(Camera2D *camera,
                             Vector2 position,
                             Vector2 viewport,
                             Vector2 world_min,
                             Vector2 world_max)
{
    if (camera == NULL) return;
    memset(camera, 0, sizeof(*camera));
    camera->position = position;
    camera->viewport = viewport;
    camera->world_min = world_min;
    camera->world_max = world_max;
    camera->zoom = 1.0f;
    camera->smoothing = 12.0f;
    camera->shake_state = 1u;
}

void ENGINE_CALL camera_set_deadzone(Camera2D *camera, Vector2 deadzone)
{
    if (camera != NULL) {
        camera->deadzone.x = fabsf(deadzone.x);
        camera->deadzone.y = fabsf(deadzone.y);
    }
}

void ENGINE_CALL camera_shake(Camera2D *camera, float strength, uint32_t seed)
{
    if (camera != NULL) {
        camera->shake_strength = strength < 0.0f ? 0.0f : strength;
        camera->shake_state = seed == 0u ? 1u : seed;
    }
}

Vector2 ENGINE_CALL camera_clamp_position(const Camera2D *camera, Vector2 position)
{
    Vector2 half;
    Vector2 result = position;
    if (camera == NULL || camera->zoom <= 0.0f) return result;
    half.x = camera->viewport.x / (2.0f * camera->zoom);
    half.y = camera->viewport.y / (2.0f * camera->zoom);
    if (camera->world_max.x - camera->world_min.x <= half.x * 2.0f) {
        result.x = (camera->world_min.x + camera->world_max.x) * 0.5f;
    } else {
        result.x = camera_clamp_float(position.x, camera->world_min.x + half.x,
                                      camera->world_max.x - half.x);
    }
    if (camera->world_max.y - camera->world_min.y <= half.y * 2.0f) {
        result.y = (camera->world_min.y + camera->world_max.y) * 0.5f;
    } else {
        result.y = camera_clamp_float(position.y, camera->world_min.y + half.y,
                                      camera->world_max.y - half.y);
    }
    return result;
}

static float camera_random(Camera2D *camera)
{
    uint32_t state = camera->shake_state;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    camera->shake_state = state;
    return (float)(state & 0xFFFFu) / 32767.5f - 1.0f;
}

void ENGINE_CALL camera_update(Camera2D *camera, Vector2 target, float delta_time)
{
    Vector2 desired;
    float blend;
    if (camera == NULL || delta_time < 0.0f) return;
    desired = camera->position;
    if (target.x - camera->position.x > camera->deadzone.x * 0.5f) {
        desired.x = target.x - camera->deadzone.x * 0.5f;
    } else if (target.x - camera->position.x < -camera->deadzone.x * 0.5f) {
        desired.x = target.x + camera->deadzone.x * 0.5f;
    }
    if (target.y - camera->position.y > camera->deadzone.y * 0.5f) {
        desired.y = target.y - camera->deadzone.y * 0.5f;
    } else if (target.y - camera->position.y < -camera->deadzone.y * 0.5f) {
        desired.y = target.y + camera->deadzone.y * 0.5f;
    }
    desired = camera_clamp_position(camera, desired);
    blend = camera->smoothing > 0.0f ? 1.0f - expf(-camera->smoothing * delta_time) : 1.0f;
    camera->position.x += (desired.x - camera->position.x) * blend;
    camera->position.y += (desired.y - camera->position.y) * blend;
    camera->position = camera_clamp_position(camera, camera->position);
    camera->shake_offset.x = camera_random(camera) * camera->shake_strength;
    camera->shake_offset.y = camera_random(camera) * camera->shake_strength;
    camera->shake_strength *= expf(-10.0f * delta_time);
    if (camera->shake_strength < 0.001f) camera->shake_strength = 0.0f;
}

Vector2 ENGINE_CALL camera_render_position(const Camera2D *camera)
{
    Vector2 result = {0.0f, 0.0f};
    if (camera != NULL) {
        result.x = camera->position.x + camera->shake_offset.x;
        result.y = camera->position.y + camera->shake_offset.y;
    }
    return result;
}

Vector2 ENGINE_CALL camera_parallax(const Camera2D *camera, Vector2 world, Vector2 factor)
{
    Vector2 result = world;
    if (camera != NULL) {
        result.x -= camera_render_position(camera).x * factor.x;
        result.y -= camera_render_position(camera).y * factor.y;
    }
    return result;
}

Vector2 ENGINE_CALL camera_screen_to_world(const Camera2D *camera, Vector2 screen)
{
    Vector2 result = screen;
    Vector2 center = camera_render_position(camera);
    result.x = center.x + (screen.x - camera->viewport.x * 0.5f) / camera->zoom;
    result.y = center.y + (screen.y - camera->viewport.y * 0.5f) / camera->zoom;
    return result;
}
