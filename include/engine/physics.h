/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_PHYSICS_H
#define ENGINE_PHYSICS_H

#include "engine/ecs.h"
#include "engine/reflection.h"
#include "engine/tilemap.h"

#include <stddef.h>
#include <stdint.h>

typedef struct Aabb {
    Vector2 min;
    Vector2 max;
} Aabb;

typedef struct Mtv {
    Vector2 normal;
    float depth;
} Mtv;

typedef struct SpatialNode {
    Entity entity;
    Aabb box;
    int32_t next;
} SpatialNode;

typedef struct SpatialHash {
    uint32_t columns;
    uint32_t rows;
    uint32_t node_capacity;
    uint32_t node_count;
    int32_t *heads;
    SpatialNode *nodes;
} SpatialHash;

typedef struct PhysicsMoveResult {
    Aabb box;
    int hit_x;
    int hit_y;
    int grounded;
    int one_way;
    int slope;
} PhysicsMoveResult;

typedef struct RaycastHit {
    int hit;
    Vector2 position;
    Vector2 normal;
    TilePoint tile;
    float distance;
} RaycastHit;

int ENGINE_CALL aabb_overlap(Aabb a, Aabb b);
int ENGINE_CALL aabb_mtv(Aabb moving, Aabb solid, Mtv *mtv);
EngineStatus ENGINE_CALL spatial_hash_init(SpatialHash *grid,
                                          Arena *arena,
                                          uint32_t columns,
                                          uint32_t rows,
                                          uint32_t node_capacity);
void ENGINE_CALL spatial_hash_clear(SpatialHash *grid);
EngineStatus ENGINE_CALL spatial_hash_insert(SpatialHash *grid, Entity entity, Aabb box);
/* Returns unique entities in deterministic insertion order. */
uint32_t ENGINE_CALL spatial_hash_query(const SpatialHash *grid,
                                       Aabb area,
                                       Entity *output,
                                       uint32_t output_capacity);

/* X then Y resolution; previous_bottom controls one-way platform acceptance. */
EngineStatus ENGINE_CALL physics_move_aabb(const Tilemap *map,
                                           Aabb box,
                                           Vector2 delta,
                                           float previous_bottom,
                                           PhysicsMoveResult *result);
/* Mask selects colliding tile flags, e.g. TILE_MASK_BLOCKS_SIGHT. */
EngineStatus ENGINE_CALL physics_raycast(const Tilemap *map,
                                        Vector2 origin,
                                        Vector2 direction,
                                        float max_distance,
                                        uint16_t mask,
                                        RaycastHit *hit);

#endif /* ENGINE_PHYSICS_H */
