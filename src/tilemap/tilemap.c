/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/tilemap.h"

#include "engine/navigation.h"
#include "cJSON.h"

#include <limits.h>
#include <string.h>

static int tile_same_kind(const Tile *base, const Tile *other)
{
    return other != NULL && other->id != 0u && other->id == base->id;
}

EngineStatus ENGINE_CALL tilemap_init(Tilemap *map,
                                     Arena *arena,
                                     uint32_t width,
                                     uint32_t height,
                                     uint32_t chunk_size)
{
    size_t tile_count;
    size_t chunk_count;
    size_t mark;
    if (map == NULL || arena == NULL || width == 0u || height == 0u ||
        chunk_size == 0u || chunk_size > 256u ||
        (size_t)width > SIZE_MAX / (size_t)height) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    tile_count = (size_t)width * height;
    if (tile_count > SIZE_MAX / TILE_LAYER_COUNT ||
        tile_count * TILE_LAYER_COUNT > SIZE_MAX / sizeof(Tile)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(map, 0, sizeof(*map));
    mark = arena->offset;
    map->tiles = (Tile *)arena_alloc(arena,
                                    tile_count * TILE_LAYER_COUNT * sizeof(Tile),
                                    _Alignof(Tile));
    map->chunks_x = (width + chunk_size - 1u) / chunk_size;
    map->chunks_y = (height + chunk_size - 1u) / chunk_size;
    chunk_count = (size_t)map->chunks_x * map->chunks_y;
    map->dirty_chunks = (uint8_t *)arena_alloc(arena, chunk_count, _Alignof(uint8_t));
    if (map->tiles == NULL || map->dirty_chunks == NULL) {
        arena->offset = mark;
        memset(map, 0, sizeof(*map));
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    memset(map->tiles, 0, tile_count * TILE_LAYER_COUNT * sizeof(Tile));
    memset(map->dirty_chunks, 1, chunk_count);
    map->width = width;
    map->height = height;
    map->chunk_size = chunk_size;
    return ENGINE_STATUS_OK;
}

int ENGINE_CALL tilemap_in_bounds(const Tilemap *map, int32_t x, int32_t y)
{
    return map != NULL && x >= 0 && y >= 0 && (uint32_t)x < map->width &&
           (uint32_t)y < map->height;
}

Tile *ENGINE_CALL tilemap_get(Tilemap *map, TileLayer layer, int32_t x, int32_t y)
{
    if (!tilemap_in_bounds(map, x, y) || layer < 0 || layer >= TILE_LAYER_COUNT) {
        return NULL;
    }
    return &map->tiles[((size_t)layer * map->height + (uint32_t)y) * map->width +
                       (uint32_t)x];
}

const Tile *ENGINE_CALL tilemap_get_const(const Tilemap *map,
                                         TileLayer layer,
                                         int32_t x,
                                         int32_t y)
{
    return tilemap_get((Tilemap *)map, layer, x, y);
}

static void tilemap_mark_dirty(Tilemap *map, int32_t x, int32_t y)
{
    int32_t chunk_x;
    int32_t chunk_y;
    if (!tilemap_in_bounds(map, x, y)) {
        return;
    }
    chunk_x = x / (int32_t)map->chunk_size;
    chunk_y = y / (int32_t)map->chunk_size;
    map->dirty_chunks[(size_t)chunk_y * map->chunks_x + (uint32_t)chunk_x] = 1u;
}

EngineStatus ENGINE_CALL tilemap_set(Tilemap *map,
                                    TileLayer layer,
                                    int32_t x,
                                    int32_t y,
                                    const Tile *tile)
{
    Tile *target;
    int32_t offset_x;
    int32_t offset_y;
    if (tile == NULL || layer < 0 || layer >= TILE_LAYER_COUNT) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    target = tilemap_get(map, layer, x, y);
    if (target == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    *target = *tile;
    for (offset_y = -1; offset_y <= 1; ++offset_y) {
        for (offset_x = -1; offset_x <= 1; ++offset_x) {
            tilemap_mark_dirty(map, x + offset_x, y + offset_y);
        }
    }
    return ENGINE_STATUS_OK;
}

uint8_t ENGINE_CALL tile_autotile4(const Tilemap *map, TileLayer layer, int32_t x, int32_t y)
{
    const Tile *base = tilemap_get_const(map, layer, x, y);
    uint8_t mask = 0u;
    if (base == NULL || base->id == 0u) {
        return 0u;
    }
    if (tile_same_kind(base, tilemap_get_const(map, layer, x, y - 1))) mask |= 1u;
    if (tile_same_kind(base, tilemap_get_const(map, layer, x + 1, y))) mask |= 2u;
    if (tile_same_kind(base, tilemap_get_const(map, layer, x, y + 1))) mask |= 4u;
    if (tile_same_kind(base, tilemap_get_const(map, layer, x - 1, y))) mask |= 8u;
    return mask;
}

uint8_t ENGINE_CALL tile_autotile8(const Tilemap *map, TileLayer layer, int32_t x, int32_t y)
{
    const Tile *base = tilemap_get_const(map, layer, x, y);
    uint8_t mask;
    static const int32_t offsets[8][2] = {
        {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}
    };
    uint32_t i;
    if (base == NULL || base->id == 0u) {
        return 0u;
    }
    mask = tile_autotile4(map, layer, x, y);
    for (i = 0u; i < 8u; ++i) {
        if ((i & 1u) != 0u &&
            tile_same_kind(base, tilemap_get_const(map, layer,
                                                   x + offsets[i][0], y + offsets[i][1]))) {
            uint8_t diagonal = (uint8_t)(1u << (i / 2u));
            mask |= (uint8_t)(diagonal << 4);
        }
    }
    return mask;
}

uint32_t ENGINE_CALL tilemap_process_visible_chunks(Tilemap *map, TileRect required)
{
    int32_t first_x;
    int32_t first_y;
    int32_t last_x;
    int32_t last_y;
    int32_t chunk_x;
    int32_t chunk_y;
    uint32_t processed = 0u;
    if (map == NULL || required.width <= 0 || required.height <= 0) {
        return 0u;
    }
    first_x = required.x / (int32_t)map->chunk_size;
    first_y = required.y / (int32_t)map->chunk_size;
    last_x = (required.x + required.width - 1) / (int32_t)map->chunk_size;
    last_y = (required.y + required.height - 1) / (int32_t)map->chunk_size;
    if (first_x < 0) first_x = 0;
    if (first_y < 0) first_y = 0;
    if (last_x >= (int32_t)map->chunks_x) last_x = (int32_t)map->chunks_x - 1;
    if (last_y >= (int32_t)map->chunks_y) last_y = (int32_t)map->chunks_y - 1;
    for (chunk_y = first_y; chunk_y <= last_y; ++chunk_y) {
        for (chunk_x = first_x; chunk_x <= last_x; ++chunk_x) {
            uint32_t chunk_index = (uint32_t)chunk_y * map->chunks_x + (uint32_t)chunk_x;
            uint32_t x;
            uint32_t y;
            uint32_t end_x;
            uint32_t end_y;
            TileLayer layer;
            if (map->dirty_chunks[chunk_index] == 0u) {
                continue;
            }
            end_x = ((uint32_t)chunk_x + 1u) * map->chunk_size;
            end_y = ((uint32_t)chunk_y + 1u) * map->chunk_size;
            if (end_x > map->width) end_x = map->width;
            if (end_y > map->height) end_y = map->height;
            for (layer = TILE_LAYER_GROUND; layer <= TILE_LAYER_PROPS; ++layer) {
                for (y = (uint32_t)chunk_y * map->chunk_size; y < end_y; ++y) {
                    for (x = (uint32_t)chunk_x * map->chunk_size; x < end_x; ++x) {
                        Tile *tile = tilemap_get(map, layer, (int32_t)x, (int32_t)y);
                        tile->autotile4 = tile_autotile4(map, layer, (int32_t)x, (int32_t)y);
                        tile->autotile8 = tile_autotile8(map, layer, (int32_t)x, (int32_t)y);
                    }
                }
            }
            map->dirty_chunks[chunk_index] = 0u;
            processed += 1u;
        }
    }
    return processed;
}

static int json_uint(const cJSON *object, const char *name, uint32_t *value)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);
    if (!cJSON_IsNumber(item) || item->valuedouble < 0.0 ||
        item->valuedouble > (double)UINT32_MAX ||
        item->valuedouble != (double)(uint32_t)item->valuedouble) {
        return 0;
    }
    *value = (uint32_t)item->valuedouble;
    return 1;
}

static int json_point(const cJSON *object, const char *name, TilePoint *point)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);
    uint32_t x;
    uint32_t y;
    if (!cJSON_IsObject(item) || !json_uint(item, "x", &x) ||
        !json_uint(item, "y", &y) || x > INT32_MAX || y > INT32_MAX) {
        return 0;
    }
    point->x = (int32_t)x;
    point->y = (int32_t)y;
    return 1;
}

EngineStatus ENGINE_CALL tilemap_load_json(Tilemap *map,
                                          Arena *arena,
                                          const char *json,
                                          size_t length)
{
    cJSON *root;
    const cJSON *tiles;
    uint32_t width;
    uint32_t height;
    uint32_t chunk_size;
    uint32_t i;
    EngineStatus status;
    TilePoint start;
    TilePoint exit_point;
    if (map == NULL || arena == NULL || json == NULL || length == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    root = cJSON_ParseWithLength(json, length);
    if (!cJSON_IsObject(root) || !json_uint(root, "width", &width) ||
        !json_uint(root, "height", &height) ||
        !json_uint(root, "chunk_size", &chunk_size) ||
        !json_point(root, "start", &start) || !json_point(root, "exit", &exit_point)) {
        cJSON_Delete(root);
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    tiles = cJSON_GetObjectItemCaseSensitive(root, "tiles");
    if (!cJSON_IsArray(tiles) || (uint32_t)cJSON_GetArraySize(tiles) != width * height) {
        cJSON_Delete(root);
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    status = tilemap_init(map, arena, width, height, chunk_size);
    if (status != ENGINE_STATUS_OK) {
        cJSON_Delete(root);
        return status;
    }
    for (i = 0u; i < width * height; ++i) {
        const cJSON *entry = cJSON_GetArrayItem(tiles, (int)i);
        Tile tile;
        memset(&tile, 0, sizeof(tile));
        if (!cJSON_IsNumber(entry) || entry->valuedouble < 0.0 ||
            entry->valuedouble > 7.0 || entry->valuedouble != (double)(int)entry->valuedouble) {
            cJSON_Delete(root);
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        tile.id = (uint32_t)entry->valuedouble;
        if (tile.id == 1u) tile.mask = TILE_MASK_SOLID;
        if (tile.id == 2u) tile.mask = TILE_MASK_ONE_WAY;
        if (tile.id == 3u) tile.mask = TILE_MASK_SLOPE_LEFT;
        if (tile.id == 4u) tile.mask = TILE_MASK_SLOPE_RIGHT;
        if (tile.id == 5u) tile.mask = TILE_MASK_BLOCKS_SIGHT;
        if (tile.id == 6u) tile.mask = TILE_MASK_WATER;
        if (tile.id == 7u) tile.mask = TILE_MASK_HAZARD;
        map->tiles[i] = tile;
        map->tiles[(size_t)TILE_LAYER_COLLISION_NAV * width * height + i] = tile;
    }
    cJSON_Delete(root);
    if (!tilemap_in_bounds(map, start.x, start.y) ||
        !tilemap_in_bounds(map, exit_point.x, exit_point.y)) {
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    return tilemap_validate_exit(map, arena, start, exit_point);
}

EngineStatus ENGINE_CALL tilemap_validate_exit(const Tilemap *map,
                                               Arena *scratch,
                                               TilePoint start,
                                               TilePoint exit_point)
{
    TilePoint *path = NULL;
    size_t path_count = 0u;
    EngineStatus status;
    if (map == NULL || scratch == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    status = navigation_find_path(map, scratch, start, exit_point, &path, &path_count);
    return status == ENGINE_STATUS_OK && path_count > 0u ? ENGINE_STATUS_OK
                                                        : ENGINE_STATUS_VALIDATION_ERROR;
}
