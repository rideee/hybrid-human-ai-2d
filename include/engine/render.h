/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_RENDER_H
#define ENGINE_RENDER_H

#include "engine/arena.h"
#include "engine/assets.h"
#include "engine/physics.h"

#include <stddef.h>
#include <stdint.h>

typedef struct RenderRect {
    float x;
    float y;
    float width;
    float height;
} RenderRect;

typedef struct RenderSprite {
    AssetHandle texture;
    Vector2 position;
    Vector2 previous_position;
    Vector2 size;
    /* Zero width/height selects the full texture; nonzero values select an atlas tile. */
    RenderRect source;
    Color tint;
    int32_t z;
    uint32_t sequence;
} RenderSprite;

typedef struct RenderQueue {
    RenderSprite *sprites;
    uint32_t capacity;
    uint32_t count;
    uint32_t next_sequence;
} RenderQueue;

typedef struct RenderStats {
    uint32_t submitted_sprites;
    uint32_t culled_sprites;
    uint32_t draw_calls;
} RenderStats;

EngineStatus ENGINE_CALL render_queue_init(RenderQueue *queue,
                                          Arena *frame_arena,
                                          uint32_t capacity);
void ENGINE_CALL render_queue_clear(RenderQueue *queue);
EngineStatus ENGINE_CALL render_queue_push(RenderQueue *queue, const RenderSprite *sprite);
Vector2 ENGINE_CALL render_interpolate(Vector2 previous, Vector2 current, float alpha);
/* Stable Z/texture ordering; alpha affects positions only, never simulation data. */
EngineStatus ENGINE_CALL render_queue_finish(RenderQueue *queue, float alpha);
/* Returns draw-call groups after culling. queue is not modified by submission. */
RenderStats ENGINE_CALL render_measure(const RenderQueue *queue,
                                       Aabb view,
                                       uint32_t *batch_offsets,
                                       uint32_t *batch_counts,
                                       uint32_t batch_capacity);

#endif /* ENGINE_RENDER_H */
