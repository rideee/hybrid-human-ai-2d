/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/navigation.h"

#include <limits.h>
#include <string.h>

static int navigation_walkable(const Tilemap *map, int32_t x, int32_t y)
{
    const Tile *tile = tilemap_get_const(map, TILE_LAYER_COLLISION_NAV, x, y);
    return tile != NULL && (tile->mask & TILE_MASK_SOLID) == 0u;
}

static uint32_t navigation_heuristic(TilePoint a, TilePoint b)
{
    uint32_t x = (uint32_t)(a.x > b.x ? a.x - b.x : b.x - a.x);
    uint32_t y = (uint32_t)(a.y > b.y ? a.y - b.y : b.y - a.y);
    return x + y;
}

EngineStatus ENGINE_CALL navigation_find_path(const Tilemap *map,
                                             Arena *scratch,
                                             TilePoint start,
                                             TilePoint goal,
                                             TilePoint **path,
                                             size_t *path_count)
{
    size_t count;
    size_t mark;
    uint32_t *cost;
    int32_t *parent;
    uint8_t *open;
    uint8_t *closed;
    size_t current;
    size_t goal_index;
    size_t length = 0u;
    static const int32_t directions[4][2] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}};
    if (map == NULL || scratch == NULL || path == NULL || path_count == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    *path = NULL;
    *path_count = 0u;
    if (!navigation_walkable(map, start.x, start.y) ||
        !navigation_walkable(map, goal.x, goal.y)) {
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    if ((size_t)map->width > SIZE_MAX / map->height) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    count = (size_t)map->width * map->height;
    goal_index = (size_t)goal.y * map->width + (uint32_t)goal.x;
    mark = scratch->offset;
    cost = (uint32_t *)arena_alloc(scratch, count * sizeof(uint32_t), _Alignof(uint32_t));
    parent = (int32_t *)arena_alloc(scratch, count * sizeof(int32_t), _Alignof(int32_t));
    open = (uint8_t *)arena_alloc(scratch, count, _Alignof(uint8_t));
    closed = (uint8_t *)arena_alloc(scratch, count, _Alignof(uint8_t));
    if (cost == NULL || parent == NULL || open == NULL || closed == NULL) {
        scratch->offset = mark;
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    memset(open, 0, count);
    memset(closed, 0, count);
    for (current = 0u; current < count; ++current) {
        cost[current] = UINT32_MAX;
        parent[current] = -1;
    }
    current = (size_t)start.y * map->width + (uint32_t)start.x;
    cost[current] = 0u;
    open[current] = 1u;
    for (;;) {
        size_t i;
        size_t best = count;
        uint32_t best_score = UINT32_MAX;
        for (i = 0u; i < count; ++i) {
            uint32_t score;
            TilePoint point;
            if (open[i] == 0u) continue;
            point.x = (int32_t)(i % map->width);
            point.y = (int32_t)(i / map->width);
            score = cost[i] + navigation_heuristic(point, goal);
            if (score < best_score) {
                best_score = score;
                best = i;
            }
        }
        if (best == count) {
            scratch->offset = mark;
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        current = best;
        if (current == goal_index) break;
        open[current] = 0u;
        closed[current] = 1u;
        for (i = 0u; i < 4u; ++i) {
            int32_t x = (int32_t)(current % map->width) + directions[i][0];
            int32_t y = (int32_t)(current / map->width) + directions[i][1];
            size_t neighbor;
            uint32_t candidate;
            if (!navigation_walkable(map, x, y)) continue;
            neighbor = (size_t)y * map->width + (uint32_t)x;
            if (closed[neighbor] != 0u || cost[current] == UINT32_MAX) continue;
            candidate = cost[current] + 1u;
            if (candidate < cost[neighbor]) {
                cost[neighbor] = candidate;
                parent[neighbor] = (int32_t)current;
                open[neighbor] = 1u;
            }
        }
    }
    current = goal_index;
    for (;;) {
        length += 1u;
        if (parent[current] < 0) break;
        current = (size_t)parent[current];
    }
    *path = (TilePoint *)arena_alloc(scratch, length * sizeof(TilePoint), _Alignof(TilePoint));
    if (*path == NULL) {
        scratch->offset = mark;
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    current = goal_index;
    for (length = 0u; current != (size_t)start.y * map->width + (uint32_t)start.x;
         ++length) {
        (*path)[length].x = (int32_t)(current % map->width);
        (*path)[length].y = (int32_t)(current / map->width);
        current = (size_t)parent[current];
    }
    (*path)[length].x = start.x;
    (*path)[length].y = start.y;
    *path_count = length + 1u;
    for (length = 0u; length < *path_count / 2u; ++length) {
        TilePoint swap = (*path)[length];
        (*path)[length] = (*path)[*path_count - length - 1u];
        (*path)[*path_count - length - 1u] = swap;
    }
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL navigation_validate_checkpoints(const Tilemap *map,
                                                        Arena *scratch,
                                                        const TilePoint *checkpoints,
                                                        size_t checkpoint_count)
{
    size_t i;
    if (map == NULL || scratch == NULL || checkpoints == NULL || checkpoint_count < 2u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    for (i = 1u; i < checkpoint_count; ++i) {
        TilePoint *path;
        size_t path_count;
        size_t mark = scratch->offset;
        EngineStatus status = navigation_find_path(map, scratch, checkpoints[i - 1u],
                                                   checkpoints[i], &path, &path_count);
        scratch->offset = mark;
        if (status != ENGINE_STATUS_OK) {
            return status;
        }
    }
    return ENGINE_STATUS_OK;
}
