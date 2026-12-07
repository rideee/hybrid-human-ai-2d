/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/render.h"

#include <string.h>

EngineStatus ENGINE_CALL render_queue_init(RenderQueue *queue,
                                          Arena *frame_arena,
                                          uint32_t capacity)
{
    if (queue == NULL || frame_arena == NULL || capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(queue, 0, sizeof(*queue));
    queue->sprites = (RenderSprite *)arena_alloc(frame_arena,
                                                capacity * sizeof(RenderSprite),
                                                _Alignof(RenderSprite));
    if (queue->sprites == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    queue->capacity = capacity;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL render_queue_clear(RenderQueue *queue)
{
    if (queue != NULL) {
        queue->count = 0u;
        queue->next_sequence = 0u;
    }
}

EngineStatus ENGINE_CALL render_queue_push(RenderQueue *queue, const RenderSprite *sprite)
{
    if (queue == NULL || sprite == NULL || sprite->texture == ASSET_INVALID_HANDLE ||
        sprite->size.x < 0.0f || sprite->size.y < 0.0f) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (queue->count >= queue->capacity) return ENGINE_STATUS_OUT_OF_MEMORY;
    queue->sprites[queue->count] = *sprite;
    queue->sprites[queue->count].sequence = queue->next_sequence++;
    queue->count += 1u;
    return ENGINE_STATUS_OK;
}

Vector2 ENGINE_CALL render_interpolate(Vector2 previous, Vector2 current, float alpha)
{
    Vector2 result;
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;
    result.x = previous.x + (current.x - previous.x) * alpha;
    result.y = previous.y + (current.y - previous.y) * alpha;
    return result;
}

static int render_before(const RenderSprite *a, const RenderSprite *b)
{
    if (a->z != b->z) return a->z < b->z;
    if (a->texture != b->texture) return a->texture < b->texture;
    return a->sequence < b->sequence;
}

EngineStatus ENGINE_CALL render_queue_finish(RenderQueue *queue, float alpha)
{
    uint32_t i;
    if (queue == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    for (i = 0u; i < queue->count; ++i) {
        uint32_t j = i;
        RenderSprite value = queue->sprites[i];
        value.position = render_interpolate(value.previous_position, value.position, alpha);
        while (j > 0u && render_before(&value, &queue->sprites[j - 1u])) {
            queue->sprites[j] = queue->sprites[j - 1u];
            j -= 1u;
        }
        queue->sprites[j] = value;
    }
    return ENGINE_STATUS_OK;
}

RenderStats ENGINE_CALL render_measure(const RenderQueue *queue,
                                       Aabb view,
                                       uint32_t *batch_offsets,
                                       uint32_t *batch_counts,
                                       uint32_t batch_capacity)
{
    RenderStats stats;
    uint32_t i;
    AssetHandle texture = ASSET_INVALID_HANDLE;
    int32_t z = 0;
    memset(&stats, 0, sizeof(stats));
    if (queue == NULL) return stats;
    for (i = 0u; i < queue->count; ++i) {
        const RenderSprite *sprite = &queue->sprites[i];
        Aabb bounds;
        bounds.min = sprite->position;
        bounds.max.x = sprite->position.x + sprite->size.x;
        bounds.max.y = sprite->position.y + sprite->size.y;
        if (!aabb_overlap(bounds, view)) {
            stats.culled_sprites += 1u;
            continue;
        }
        if (stats.submitted_sprites == 0u || sprite->texture != texture || sprite->z != z) {
            if (batch_offsets != NULL && batch_counts != NULL &&
                stats.draw_calls < batch_capacity) {
                batch_offsets[stats.draw_calls] = i;
                batch_counts[stats.draw_calls] = 0u;
            }
            stats.draw_calls += 1u;
            texture = sprite->texture;
            z = sprite->z;
        }
        if (batch_counts != NULL && stats.draw_calls <= batch_capacity) {
            batch_counts[stats.draw_calls - 1u] += 1u;
        }
        stats.submitted_sprites += 1u;
    }
    return stats;
}
