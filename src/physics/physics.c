/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/physics.h"

#include <math.h>
#include <string.h>

#define PHYSICS_EPSILON 0.0001f

static int physics_floor(float value)
{
    int integer = (int)value;
    return value < (float)integer ? integer - 1 : integer;
}

static int valid_box(Aabb box)
{
    return box.min.x < box.max.x && box.min.y < box.max.y;
}

int ENGINE_CALL aabb_overlap(Aabb a, Aabb b)
{
    return a.min.x < b.max.x && a.max.x > b.min.x &&
           a.min.y < b.max.y && a.max.y > b.min.y;
}

int ENGINE_CALL aabb_mtv(Aabb moving, Aabb solid, Mtv *mtv)
{
    float left;
    float right;
    float up;
    float down;
    if (mtv == NULL || !aabb_overlap(moving, solid)) {
        return 0;
    }
    left = moving.max.x - solid.min.x;
    right = solid.max.x - moving.min.x;
    up = moving.max.y - solid.min.y;
    down = solid.max.y - moving.min.y;
    mtv->normal.x = 0.0f;
    mtv->normal.y = 0.0f;
    mtv->depth = left;
    mtv->normal.x = -1.0f;
    if (right < mtv->depth) {
        mtv->depth = right;
        mtv->normal.x = 1.0f;
    }
    if (up < mtv->depth) {
        mtv->depth = up;
        mtv->normal.x = 0.0f;
        mtv->normal.y = -1.0f;
    }
    if (down < mtv->depth) {
        mtv->depth = down;
        mtv->normal.x = 0.0f;
        mtv->normal.y = 1.0f;
    }
    return 1;
}

EngineStatus ENGINE_CALL spatial_hash_init(SpatialHash *grid,
                                          Arena *arena,
                                          uint32_t columns,
                                          uint32_t rows,
                                          uint32_t node_capacity)
{
    size_t bucket_count;
    if (grid == NULL || arena == NULL || columns == 0u || rows == 0u ||
        node_capacity == 0u || (size_t)columns > SIZE_MAX / rows) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(grid, 0, sizeof(*grid));
    bucket_count = (size_t)columns * rows;
    grid->heads = (int32_t *)arena_alloc(arena, bucket_count * sizeof(int32_t),
                                        _Alignof(int32_t));
    grid->nodes = (SpatialNode *)arena_alloc(arena,
                                            (size_t)node_capacity * sizeof(SpatialNode),
                                            _Alignof(SpatialNode));
    if (grid->heads == NULL || grid->nodes == NULL) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    grid->columns = columns;
    grid->rows = rows;
    grid->node_capacity = node_capacity;
    spatial_hash_clear(grid);
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL spatial_hash_clear(SpatialHash *grid)
{
    if (grid != NULL) {
        size_t i;
        for (i = 0u; i < (size_t)grid->columns * grid->rows; ++i) {
            grid->heads[i] = -1;
        }
        grid->node_count = 0u;
    }
}

EngineStatus ENGINE_CALL spatial_hash_insert(SpatialHash *grid, Entity entity, Aabb box)
{
    int min_x;
    int min_y;
    int max_x;
    int max_y;
    int x;
    int y;
    if (grid == NULL || entity == ECS_INVALID_ENTITY || !valid_box(box)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    min_x = physics_floor(box.min.x);
    min_y = physics_floor(box.min.y);
    max_x = physics_floor(box.max.x - PHYSICS_EPSILON);
    max_y = physics_floor(box.max.y - PHYSICS_EPSILON);
    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= (int)grid->columns) max_x = (int)grid->columns - 1;
    if (max_y >= (int)grid->rows) max_y = (int)grid->rows - 1;
    if (max_x < 0 || max_y < 0 || min_x >= (int)grid->columns ||
        min_y >= (int)grid->rows) {
        return ENGINE_STATUS_OK;
    }
    for (y = min_y; y <= max_y; ++y) {
        for (x = min_x; x <= max_x; ++x) {
            uint32_t bucket = (uint32_t)y * grid->columns + (uint32_t)x;
            SpatialNode *node;
            if (grid->node_count >= grid->node_capacity) {
                return ENGINE_STATUS_OUT_OF_MEMORY;
            }
            node = &grid->nodes[grid->node_count];
            node->entity = entity;
            node->box = box;
            node->next = grid->heads[bucket];
            grid->heads[bucket] = (int32_t)grid->node_count;
            grid->node_count += 1u;
        }
    }
    return ENGINE_STATUS_OK;
}

uint32_t ENGINE_CALL spatial_hash_query(const SpatialHash *grid,
                                       Aabb area,
                                       Entity *output,
                                       uint32_t output_capacity)
{
    uint32_t count = 0u;
    uint32_t i;
    if (grid == NULL || output == NULL || output_capacity == 0u || !valid_box(area)) {
        return 0u;
    }
    for (i = 0u; i < grid->node_count; ++i) {
        uint32_t previous;
        int duplicate = 0;
        if (!aabb_overlap(grid->nodes[i].box, area)) {
            continue;
        }
        for (previous = 0u; previous < count; ++previous) {
            if (output[previous] == grid->nodes[i].entity) {
                duplicate = 1;
                break;
            }
        }
        if (!duplicate && count < output_capacity) {
            output[count++] = grid->nodes[i].entity;
        }
    }
    return count;
}

static int tile_is_solid(const Tile *tile)
{
    return tile != NULL && (tile->mask & TILE_MASK_SOLID) != 0u;
}

static int tile_is_slope(const Tile *tile)
{
    return tile != NULL && (tile->mask & (TILE_MASK_SLOPE_LEFT | TILE_MASK_SLOPE_RIGHT)) != 0u;
}

static float slope_floor(const Tile *tile, int32_t tile_x, int32_t tile_y, float x)
{
    float fraction = x - (float)tile_x;
    if (fraction < 0.0f) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;
    if ((tile->mask & TILE_MASK_SLOPE_RIGHT) != 0u) {
        fraction = 1.0f - fraction;
    }
    return (float)tile_y + fraction;
}

static void resolve_x(const Tilemap *map, Aabb *box, float delta, PhysicsMoveResult *result)
{
    int min_y = physics_floor(box->min.y + PHYSICS_EPSILON);
    int max_y = physics_floor(box->max.y - PHYSICS_EPSILON);
    int min_x = physics_floor(box->min.x);
    int max_x = physics_floor(box->max.x - PHYSICS_EPSILON);
    int x;
    int y;
    if (delta > 0.0f) {
        for (x = max_x; x >= min_x; --x) {
            for (y = min_y; y <= max_y; ++y) {
                if (tile_is_solid(tilemap_get_const(map, TILE_LAYER_COLLISION_NAV, x, y))) {
                    box->min.x = (float)x - (box->max.x - box->min.x) - PHYSICS_EPSILON;
                    box->max.x = (float)x - PHYSICS_EPSILON;
                    result->hit_x = 1;
                    return;
                }
            }
        }
    } else if (delta < 0.0f) {
        for (x = min_x; x <= max_x; ++x) {
            for (y = min_y; y <= max_y; ++y) {
                if (tile_is_solid(tilemap_get_const(map, TILE_LAYER_COLLISION_NAV, x, y))) {
                    float width = box->max.x - box->min.x;
                    box->min.x = (float)x + 1.0f + PHYSICS_EPSILON;
                    box->max.x = box->min.x + width;
                    result->hit_x = 1;
                    return;
                }
            }
        }
    }
}

static void resolve_y(const Tilemap *map,
                      Aabb *box,
                      float delta,
                      float previous_bottom,
                      PhysicsMoveResult *result)
{
    int min_x = physics_floor(box->min.x + PHYSICS_EPSILON);
    int max_x = physics_floor(box->max.x - PHYSICS_EPSILON);
    int min_y = physics_floor(box->min.y);
    int max_y = physics_floor(box->max.y + PHYSICS_EPSILON);
    int x;
    int y;
    float best = delta >= 0.0f ? box->max.y : box->min.y;
    int found = 0;
    for (y = min_y; y <= max_y; ++y) {
        for (x = min_x; x <= max_x; ++x) {
            const Tile *tile = tilemap_get_const(map, TILE_LAYER_COLLISION_NAV, x, y);
            float boundary = (float)y;
            int accepted = 0;
            if (delta >= 0.0f) {
                boundary += 1.0f;
                if (tile_is_slope(tile)) {
                    boundary = slope_floor(tile, x, y, (box->min.x + box->max.x) * 0.5f);
                    accepted = box->max.y >= boundary &&
                               previous_bottom <= boundary + 1.01f;
                    if (accepted) result->slope = 1;
                } else if (tile_is_solid(tile)) {
                    boundary = (float)y;
                    accepted = previous_bottom <= boundary + PHYSICS_EPSILON;
                } else if (tile != NULL && (tile->mask & TILE_MASK_ONE_WAY) != 0u) {
                    boundary = (float)y;
                    accepted = previous_bottom <= boundary + PHYSICS_EPSILON;
                    if (accepted) result->one_way = 1;
                }
                if (accepted && (!found || boundary < best)) {
                    best = boundary;
                    found = 1;
                }
            } else if (tile_is_solid(tile)) {
                boundary = (float)y + 1.0f;
                if (!found || boundary > best) {
                    best = boundary;
                    found = 1;
                }
            }
        }
    }
    if (found) {
        float height = box->max.y - box->min.y;
        if (delta >= 0.0f) {
            box->max.y = best - PHYSICS_EPSILON;
            box->min.y = box->max.y - height;
            result->grounded = 1;
        } else {
            box->min.y = best + PHYSICS_EPSILON;
            box->max.y = box->min.y + height;
        }
        result->hit_y = 1;
    }
}

EngineStatus ENGINE_CALL physics_move_aabb(const Tilemap *map,
                                           Aabb box,
                                           Vector2 delta,
                                           float previous_bottom,
                                           PhysicsMoveResult *result)
{
    if (map == NULL || result == NULL || !valid_box(box)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof(*result));
    box.min.x += delta.x;
    box.max.x += delta.x;
    resolve_x(map, &box, delta.x, result);
    box.min.y += delta.y;
    box.max.y += delta.y;
    resolve_y(map, &box, delta.y, previous_bottom, result);
    result->box = box;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL physics_raycast(const Tilemap *map,
                                        Vector2 origin,
                                        Vector2 direction,
                                        float max_distance,
                                        uint16_t mask,
                                        RaycastHit *hit)
{
    float length;
    int x;
    int y;
    int step_x;
    int step_y;
    float delta_x;
    float delta_y;
    float next_x;
    float next_y;
    float distance = 0.0f;
    Vector2 normal;
    if (map == NULL || hit == NULL || mask == 0u || max_distance < 0.0f) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(hit, 0, sizeof(*hit));
    length = sqrtf(direction.x * direction.x + direction.y * direction.y);
    if (length <= PHYSICS_EPSILON) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    direction.x /= length;
    direction.y /= length;
    x = physics_floor(origin.x);
    y = physics_floor(origin.y);
    step_x = direction.x > 0.0f ? 1 : -1;
    step_y = direction.y > 0.0f ? 1 : -1;
    delta_x = direction.x != 0.0f ? fabsf(1.0f / direction.x) : INFINITY;
    delta_y = direction.y != 0.0f ? fabsf(1.0f / direction.y) : INFINITY;
    next_x = direction.x > 0.0f ? ((float)x + 1.0f - origin.x) / direction.x
                                : ((float)x - origin.x) / direction.x;
    next_y = direction.y > 0.0f ? ((float)y + 1.0f - origin.y) / direction.y
                                : ((float)y - origin.y) / direction.y;
    if (direction.x == 0.0f) next_x = INFINITY;
    if (direction.y == 0.0f) next_y = INFINITY;
    normal.x = 0.0f;
    normal.y = 0.0f;
    while (distance <= max_distance && tilemap_in_bounds(map, x, y)) {
        const Tile *tile = tilemap_get_const(map, TILE_LAYER_COLLISION_NAV, x, y);
        if (tile != NULL && (tile->mask & mask) != 0u) {
            hit->hit = 1;
            hit->position.x = origin.x + direction.x * distance;
            hit->position.y = origin.y + direction.y * distance;
            hit->normal = normal;
            hit->tile.x = x;
            hit->tile.y = y;
            hit->distance = distance;
            return ENGINE_STATUS_OK;
        }
        if (next_x < next_y) {
            distance = next_x;
            next_x += delta_x;
            x += step_x;
            normal.x = (float)-step_x;
            normal.y = 0.0f;
        } else {
            distance = next_y;
            next_y += delta_y;
            y += step_y;
            normal.x = 0.0f;
            normal.y = (float)-step_y;
        }
    }
    return ENGINE_STATUS_OK;
}
