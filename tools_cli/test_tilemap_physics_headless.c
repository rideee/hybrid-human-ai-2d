/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/navigation.h"
#include "engine/physics.h"
#include "engine/tilemap.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "CHECK FAILED: %s (%s:%d)\n",                   \
                    #condition, __FILE__, __LINE__);                           \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static Tile make_tile(uint32_t id, uint16_t mask)
{
    Tile tile;
    memset(&tile, 0, sizeof(tile));
    tile.id = id;
    tile.mask = mask;
    return tile;
}

static int test_tilemap_chunks_autotile(void)
{
    Arena arena;
    Tilemap map;
    Tile tile = make_tile(1u, TILE_MASK_SOLID);
    TileRect visible = {0, 0, 16, 16};
    int x;
    int y;
    CHECK(arena_init(&arena, 1024u * 1024u) == ENGINE_STATUS_OK);
    CHECK(tilemap_init(&map, &arena, 65u, 65u, 32u) == ENGINE_STATUS_OK);
    CHECK(map.chunks_x == 3u && map.chunks_y == 3u);
    CHECK(tilemap_process_visible_chunks(&map, visible) == 1u);
    CHECK(tilemap_process_visible_chunks(&map, visible) == 0u);
    for (y = 31; y <= 33; ++y) {
        for (x = 31; x <= 33; ++x) {
            CHECK(tilemap_set(&map, TILE_LAYER_GROUND, x, y, &tile) == ENGINE_STATUS_OK);
        }
    }
    visible.x = 16;
    visible.y = 16;
    visible.width = 32;
    visible.height = 32;
    CHECK(tilemap_process_visible_chunks(&map, visible) == 4u);
    CHECK(tilemap_get(&map, TILE_LAYER_GROUND, 32, 32)->autotile4 == 15u);
    CHECK(tilemap_get(&map, TILE_LAYER_GROUND, 32, 32)->autotile8 == 255u);
    CHECK(tilemap_get(&map, TILE_LAYER_GROUND, 31, 32)->autotile4 == 7u);
    CHECK(tilemap_get(&map, TILE_LAYER_GROUND, -1, 0) == NULL);
    CHECK(tilemap_set(&map, TILE_LAYER_GROUND, 65, 0, &tile) ==
          ENGINE_STATUS_INVALID_ARGUMENT);
    arena_free(&arena);
    return 0;
}

static int test_spatial_and_mtv(void)
{
    Arena arena;
    SpatialHash grid;
    Entity output[4];
    Aabb a = {{0.0f, 0.0f}, {2.0f, 2.0f}};
    Aabb b = {{1.5f, 0.25f}, {3.0f, 2.0f}};
    Mtv mtv;
    CHECK(arena_init(&arena, 65536u) == ENGINE_STATUS_OK);
    CHECK(aabb_overlap(a, b));
    CHECK(aabb_mtv(a, b, &mtv));
    CHECK(mtv.normal.x == -1.0f && mtv.depth > 0.49f && mtv.depth < 0.51f);
    CHECK(spatial_hash_init(&grid, &arena, 4u, 4u, 16u) == ENGINE_STATUS_OK);
    CHECK(spatial_hash_insert(&grid, 100u, a) == ENGINE_STATUS_OK);
    CHECK(spatial_hash_insert(&grid, 101u, b) == ENGINE_STATUS_OK);
    CHECK(grid.node_count > 2u);
    CHECK(spatial_hash_query(&grid, a, output, 4u) == 2u);
    CHECK(output[0] == 100u && output[1] == 101u);
    spatial_hash_clear(&grid);
    CHECK(grid.node_count == 0u && spatial_hash_query(&grid, a, output, 4u) == 0u);
    arena_free(&arena);
    return 0;
}

static int test_tile_collisions(void)
{
    Arena arena;
    Tilemap map;
    Tile solid = make_tile(1u, TILE_MASK_SOLID);
    Tile one_way = make_tile(2u, TILE_MASK_ONE_WAY);
    Tile slope = make_tile(3u, TILE_MASK_SLOPE_RIGHT);
    Aabb box = {{0.2f, 0.2f}, {0.8f, 0.8f}};
    Vector2 delta = {0.0f, 0.0f};
    PhysicsMoveResult result;
    RaycastHit hit;
    Vector2 origin = {0.5f, 0.5f};
    Vector2 direction = {1.0f, 0.0f};
    CHECK(arena_init(&arena, 65536u) == ENGINE_STATUS_OK);
    CHECK(tilemap_init(&map, &arena, 8u, 8u, 4u) == ENGINE_STATUS_OK);
    CHECK(tilemap_set(&map, TILE_LAYER_COLLISION_NAV, 3, 0, &solid) == ENGINE_STATUS_OK);
    CHECK(tilemap_set(&map, TILE_LAYER_COLLISION_NAV, 1, 3, &one_way) == ENGINE_STATUS_OK);
    CHECK(tilemap_set(&map, TILE_LAYER_COLLISION_NAV, 3, 3, &slope) == ENGINE_STATUS_OK);
    CHECK(physics_raycast(&map, origin, direction, 8.0f, TILE_MASK_SOLID, &hit) ==
          ENGINE_STATUS_OK);
    CHECK(hit.hit && hit.tile.x == 3 && hit.distance > 2.49f && hit.distance < 2.51f);

    box.min.x = 1.2f; box.max.x = 1.8f;
    box.min.y = 0.2f; box.max.y = 0.8f;
    delta.y = 0.5f;
    CHECK(physics_move_aabb(&map, box, delta, box.max.y, &result) == ENGINE_STATUS_OK);
    CHECK(!result.hit_y && result.box.max.y > 1.29f);
    box = result.box;
    delta.y = 2.0f;
    CHECK(physics_move_aabb(&map, box, delta, box.max.y, &result) == ENGINE_STATUS_OK);
    CHECK(result.hit_y && result.grounded && result.one_way);
    CHECK(result.box.max.y < 3.0f && result.box.max.y > 2.99f);

    box.min.x = 3.2f; box.max.x = 3.8f;
    box.min.y = 3.0f; box.max.y = 3.5f;
    delta.y = 0.25f;
    CHECK(physics_move_aabb(&map, box, delta, box.max.y, &result) == ENGINE_STATUS_OK);
    CHECK(result.slope && result.grounded);
    CHECK(result.box.max.y < 3.51f && result.box.max.y > 3.49f);

    box.min.x = 1.8f; box.max.x = 2.4f;
    box.min.y = 0.2f; box.max.y = 0.8f;
    delta.x = 1.0f; delta.y = 0.0f;
    CHECK(physics_move_aabb(&map, box, delta, box.max.y, &result) == ENGINE_STATUS_OK);
    CHECK(result.hit_x && result.box.max.x < 3.0f && result.box.max.x > 2.99f);
    arena_free(&arena);
    return 0;
}

static int test_navigation_repeatable(void)
{
    Arena arena;
    Arena scratch;
    Tilemap map;
    Tile solid = make_tile(1u, TILE_MASK_SOLID);
    TilePoint start = {0, 0};
    TilePoint goal = {4, 0};
    TilePoint *first;
    TilePoint *second;
    size_t first_count;
    size_t second_count;
    TilePoint checkpoints[3];
    size_t i;
    int detour = 0;
    int y;
    CHECK(arena_init(&arena, 65536u) == ENGINE_STATUS_OK);
    CHECK(arena_init(&scratch, 65536u) == ENGINE_STATUS_OK);
    CHECK(tilemap_init(&map, &arena, 5u, 5u, 32u) == ENGINE_STATUS_OK);
    for (y = 0; y < 4; ++y) {
        CHECK(tilemap_set(&map, TILE_LAYER_COLLISION_NAV, 2, y, &solid) == ENGINE_STATUS_OK);
    }
    CHECK(navigation_find_path(&map, &scratch, start, goal, &first, &first_count) ==
          ENGINE_STATUS_OK);
    CHECK(first_count == 13u);
    for (i = 0u; i < first_count; ++i) {
        if (first[i].y == 4) detour = 1;
    }
    CHECK(detour && first[first_count - 1u].x == 4 && first[first_count - 1u].y == 0);
    CHECK(navigation_find_path(&map, &scratch, start, goal, &second, &second_count) ==
          ENGINE_STATUS_OK);
    CHECK(first_count == second_count);
    CHECK(memcmp(first, second, first_count * sizeof(TilePoint)) == 0);
    checkpoints[0] = start;
    checkpoints[1].x = 0; checkpoints[1].y = 4;
    checkpoints[2] = goal;
    CHECK(navigation_validate_checkpoints(&map, &scratch, checkpoints, 3u) == ENGINE_STATUS_OK);
    CHECK(tilemap_set(&map, TILE_LAYER_COLLISION_NAV, 2, 4, &solid) == ENGINE_STATUS_OK);
    CHECK(navigation_find_path(&map, &scratch, start, goal, &second, &second_count) ==
          ENGINE_STATUS_VALIDATION_ERROR);
    arena_free(&scratch);
    arena_free(&arena);
    return 0;
}

static int test_json_validation(void)
{
    Arena arena;
    Tilemap map;
    const char *valid =
        "{\"width\":5,\"height\":5,\"chunk_size\":32,"
        "\"tiles\":[0,0,0,0,0, 0,0,1,0,0, 0,0,1,0,0,"
        "0,0,1,0,0, 0,0,0,0,0],\"start\":{\"x\":0,\"y\":0},"
        "\"exit\":{\"x\":4,\"y\":0}}";
    const char *unreachable =
        "{\"width\":3,\"height\":3,\"chunk_size\":32,"
        "\"tiles\":[0,1,0,0,1,0,0,1,0],\"start\":{\"x\":0,\"y\":0},"
        "\"exit\":{\"x\":2,\"y\":0}}";
    CHECK(arena_init(&arena, 131072u) == ENGINE_STATUS_OK);
    CHECK(tilemap_load_json(&map, &arena, valid, strlen(valid)) == ENGINE_STATUS_OK);
    arena_reset(&arena);
    CHECK(tilemap_load_json(&map, &arena, unreachable, strlen(unreachable)) ==
          ENGINE_STATUS_VALIDATION_ERROR);
    arena_reset(&arena);
    CHECK(tilemap_load_json(&map, &arena, "{bad", 4u) == ENGINE_STATUS_VALIDATION_ERROR);
    arena_free(&arena);
    return 0;
}

int main(void)
{
    CHECK(test_tilemap_chunks_autotile() == 0);
    CHECK(test_spatial_and_mtv() == 0);
    CHECK(test_tile_collisions() == 0);
    CHECK(test_navigation_repeatable() == 0);
    CHECK(test_json_validation() == 0);
    puts("Tilemap, physics, and navigation headless tests passed.");
    return 0;
}
