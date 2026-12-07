/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_TILEMAP_H
#define ENGINE_TILEMAP_H

#include "engine/arena.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

#define TILEMAP_DEFAULT_CHUNK_SIZE 32u

typedef enum TileLayer {
    TILE_LAYER_GROUND = 0,
    TILE_LAYER_PROPS = 1,
    TILE_LAYER_COLLISION_NAV = 2,
    TILE_LAYER_TRIGGERS = 3,
    TILE_LAYER_OVERHEAD = 4,
    TILE_LAYER_COUNT = 5
} TileLayer;

typedef enum TileMask {
    TILE_MASK_SOLID = 1u << 0,
    TILE_MASK_ONE_WAY = 1u << 1,
    TILE_MASK_SLOPE_LEFT = 1u << 2,
    TILE_MASK_SLOPE_RIGHT = 1u << 3,
    TILE_MASK_BLOCKS_SIGHT = 1u << 4,
    TILE_MASK_WATER = 1u << 5,
    TILE_MASK_HAZARD = 1u << 6
} TileMask;

typedef struct Tile {
    uint32_t id;
    uint16_t mask;
    uint8_t autotile4;
    uint8_t autotile8;
} Tile;

typedef struct TilePoint {
    int32_t x;
    int32_t y;
} TilePoint;

typedef struct TileRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} TileRect;

typedef struct Tilemap {
    uint32_t width;
    uint32_t height;
    uint32_t chunk_size;
    uint32_t chunks_x;
    uint32_t chunks_y;
    Tile *tiles;
    uint8_t *dirty_chunks;
} Tilemap;

EngineStatus ENGINE_CALL tilemap_init(Tilemap *map,
                                     Arena *arena,
                                     uint32_t width,
                                     uint32_t height,
                                     uint32_t chunk_size);
int ENGINE_CALL tilemap_in_bounds(const Tilemap *map, int32_t x, int32_t y);
Tile *ENGINE_CALL tilemap_get(Tilemap *map, TileLayer layer, int32_t x, int32_t y);
const Tile *ENGINE_CALL tilemap_get_const(const Tilemap *map,
                                         TileLayer layer,
                                         int32_t x,
                                         int32_t y);
EngineStatus ENGINE_CALL tilemap_set(Tilemap *map,
                                    TileLayer layer,
                                    int32_t x,
                                    int32_t y,
                                    const Tile *tile);
/* Processes only dirty chunks intersecting the visible/required tile rectangle. */
uint32_t ENGINE_CALL tilemap_process_visible_chunks(Tilemap *map, TileRect required);
uint8_t ENGINE_CALL tile_autotile4(const Tilemap *map, TileLayer layer, int32_t x, int32_t y);
uint8_t ENGINE_CALL tile_autotile8(const Tilemap *map, TileLayer layer, int32_t x, int32_t y);
/* Loads width, height, chunk_size, tiles, start, and exit from strict JSON. */
EngineStatus ENGINE_CALL tilemap_load_json(Tilemap *map,
                                          Arena *arena,
                                          const char *json,
                                          size_t length);
EngineStatus ENGINE_CALL tilemap_validate_exit(const Tilemap *map,
                                               Arena *scratch,
                                               TilePoint start,
                                               TilePoint exit_point);

#endif /* ENGINE_TILEMAP_H */
