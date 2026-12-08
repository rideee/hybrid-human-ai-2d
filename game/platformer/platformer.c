/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "platformer.h"

#include <math.h>
#include <string.h>

#define PLAYER_WIDTH 0.65f
#define PLAYER_HEIGHT 0.90f
#define ENEMY_WIDTH 0.75f
#define ENEMY_HEIGHT 0.75f
#define PLAYER_SPEED 5.2f
#define ENEMY_SPEED 1.5f
#define GRAVITY 25.0f
#define JUMP_SPEED 10.5f
#define FIXED_DT (1.0f / 60.0f)
#define GATE_X 37.0f
#define CHECKPOINT_X 23.0f
#define SWITCH_X 29.0f
#define EXIT_X 45.0f

static Aabb body_at(float x, float bottom, float width, float height)
{
    Aabb body;
    body.min.x = x;
    body.min.y = bottom - height;
    body.max.x = x + width;
    body.max.y = bottom;
    return body;
}

static void sync_body(PlatformerGame *game, Entity entity, const Aabb *body)
{
    Aabb *component = (Aabb *)ecs_get_component(&game->ecs, entity, PLATFORMER_COMPONENT_BODY);
    if (component != NULL) *component = *body;
}

void ENGINE_CALL platformer_input_map(InputActionMap *map)
{
    input_action_map_clear(map);
    (void)input_bind(map, PLATFORMER_ACTION_LEFT, INPUT_DEVICE_KEYBOARD, 263);
    (void)input_bind(map, PLATFORMER_ACTION_LEFT, INPUT_DEVICE_KEYBOARD, 65);
    (void)input_bind(map, PLATFORMER_ACTION_RIGHT, INPUT_DEVICE_KEYBOARD, 262);
    (void)input_bind(map, PLATFORMER_ACTION_RIGHT, INPUT_DEVICE_KEYBOARD, 68);
    (void)input_bind(map, PLATFORMER_ACTION_JUMP, INPUT_DEVICE_KEYBOARD, 32);
    (void)input_bind(map, PLATFORMER_ACTION_JUMP, INPUT_DEVICE_KEYBOARD, 265);
    (void)input_bind(map, PLATFORMER_ACTION_JUMP, INPUT_DEVICE_KEYBOARD, 87);
    (void)input_bind(map, PLATFORMER_ACTION_INTERACT, INPUT_DEVICE_KEYBOARD, 69);
    (void)input_configure_timing(map, PLATFORMER_ACTION_JUMP, 6u, 6u);
}

EngineStatus ENGINE_CALL platformer_init(PlatformerGame *game, const char *map_json, size_t map_size)
{
    InputActionMap map;
    EngineStatus status;
    if (game == NULL || map_json == NULL || map_size == 0u) return ENGINE_STATUS_INVALID_ARGUMENT;
    memset(game, 0, sizeof(*game));
    status = arena_init(&game->arena, 4u * 1024u * 1024u);
    if (status != ENGINE_STATUS_OK) return status;
    status = arena_init(&game->scratch, 256u * 1024u);
    if (status != ENGINE_STATUS_OK) {
        arena_free(&game->arena);
        return status;
    }
    status = tilemap_load_json(&game->map, &game->arena, map_json, map_size);
    if (status != ENGINE_STATUS_OK) return status;
    status = ecs_init(&game->ecs, &game->arena, 4u, 1u);
    if (status != ENGINE_STATUS_OK) return status;
    status = ecs_register_component(&game->ecs, PLATFORMER_COMPONENT_BODY, sizeof(Aabb), _Alignof(Aabb));
    if (status != ENGINE_STATUS_OK) return status;
    game->player_entity = ecs_create_entity(&game->ecs);
    game->enemy_entity = ecs_create_entity(&game->ecs);
    if (game->player_entity == ECS_INVALID_ENTITY || game->enemy_entity == ECS_INVALID_ENTITY) {
        return ENGINE_STATUS_FAILURE;
    }
    game->player = body_at(2.0f, 12.0f, PLAYER_WIDTH, PLAYER_HEIGHT);
    game->enemy = body_at(16.0f, 12.0f, ENEMY_WIDTH, ENEMY_HEIGHT);
    status = ecs_add_component(&game->ecs, game->player_entity, PLATFORMER_COMPONENT_BODY, &game->player);
    if (status != ENGINE_STATUS_OK) return status;
    status = ecs_add_component(&game->ecs, game->enemy_entity, PLATFORMER_COMPONENT_BODY, &game->enemy);
    if (status != ENGINE_STATUS_OK) return status;
    platformer_input_map(&map);
    input_init(&game->input, &map);
    game->enemy_direction = 1.0f;
    game->enemy_active = 1;
    game->grounded = 1;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL platformer_shutdown(PlatformerGame *game)
{
    if (game == NULL) return;
    arena_free(&game->scratch);
    arena_free(&game->arena);
    memset(game, 0, sizeof(*game));
}

void ENGINE_CALL platformer_respawn(PlatformerGame *game)
{
    float x = game->checkpoint ? CHECKPOINT_X : 2.0f;
    game->player = body_at(x, 12.0f, PLAYER_WIDTH, PLAYER_HEIGHT);
    game->previous_player = game->player;
    game->player_velocity.x = 0.0f;
    game->player_velocity.y = 0.0f;
    game->grounded = 1;
    game->enemy = body_at(16.0f, 12.0f, ENEMY_WIDTH, ENEMY_HEIGHT);
    game->enemy_direction = 1.0f;
    sync_body(game, game->player_entity, &game->player);
    sync_body(game, game->enemy_entity, &game->enemy);
}

static int hazard_at(const PlatformerGame *game, const Aabb *body)
{
    int min_x = (int)floorf(body->min.x + 0.05f);
    int max_x = (int)floorf(body->max.x - 0.05f);
    int min_y = (int)floorf(body->min.y + 0.05f);
    int max_y = (int)floorf(body->max.y - 0.01f);
    int x;
    int y;
    for (y = min_y; y <= max_y; ++y) {
        for (x = min_x; x <= max_x; ++x) {
            const Tile *tile = tilemap_get_const(&game->map, TILE_LAYER_COLLISION_NAV, x, y);
            if (tile != NULL && (tile->mask & TILE_MASK_HAZARD) != 0u) return 1;
        }
    }
    return 0;
}

static void close_gate(PlatformerGame *game, float delta_x)
{
    if (game->switch_active || game->player.max.y <= 8.0f) return;
    if (delta_x > 0.0f && game->player.min.x < GATE_X && game->player.max.x > GATE_X) {
        game->player.min.x = GATE_X - PLAYER_WIDTH - 0.001f;
        game->player.max.x = GATE_X - 0.001f;
        game->player_velocity.x = 0.0f;
    } else if (delta_x < 0.0f && game->player.max.x > GATE_X + 1.0f &&
               game->player.min.x < GATE_X + 1.0f) {
        game->player.min.x = GATE_X + 1.001f;
        game->player.max.x = game->player.min.x + PLAYER_WIDTH;
        game->player_velocity.x = 0.0f;
    }
}

static int enemy_floor_ahead(const PlatformerGame *game)
{
    int x = (int)floorf(game->enemy_direction > 0.0f ? game->enemy.max.x + 0.08f
                                                     : game->enemy.min.x - 0.08f);
    int y = (int)floorf(game->enemy.max.y + 0.08f);
    const Tile *tile = tilemap_get_const(&game->map, TILE_LAYER_COLLISION_NAV, x, y);
    return tile != NULL && (tile->mask & (TILE_MASK_SOLID | TILE_MASK_ONE_WAY)) != 0u;
}

static void update_enemy(PlatformerGame *game)
{
    Vector2 delta;
    PhysicsMoveResult moved;
    if (!game->enemy_active) return;
    if (!enemy_floor_ahead(game)) game->enemy_direction = -game->enemy_direction;
    delta.x = game->enemy_direction * ENEMY_SPEED * FIXED_DT;
    delta.y = 0.15f;
    if (physics_move_aabb(&game->map, game->enemy, delta, game->enemy.max.y, &moved) != ENGINE_STATUS_OK) return;
    game->enemy = moved.box;
    if (moved.hit_x) game->enemy_direction = -game->enemy_direction;
    if (game->enemy.min.x < 14.0f) game->enemy_direction = 1.0f;
    if (game->enemy.max.x > 21.0f) game->enemy_direction = -1.0f;
    sync_body(game, game->enemy_entity, &game->enemy);
}

static EngineStatus update_player(PlatformerGame *game)
{
    Vector2 delta;
    PhysicsMoveResult moved;
    float direction = 0.0f;
    if (input_action_down(&game->input, PLATFORMER_ACTION_LEFT)) direction -= 1.0f;
    if (input_action_down(&game->input, PLATFORMER_ACTION_RIGHT)) direction += 1.0f;
    game->player_velocity.x = direction * PLAYER_SPEED;
    if (input_update_coyote(&game->input, PLATFORMER_ACTION_JUMP, game->grounded) != ENGINE_STATUS_OK) {
        return ENGINE_STATUS_FAILURE;
    }
    if (input_buffer_remaining(&game->input, PLATFORMER_ACTION_JUMP) > 0u &&
        (game->grounded || input_can_use_coyote(&game->input, PLATFORMER_ACTION_JUMP))) {
        game->player_velocity.y = -JUMP_SPEED;
        game->grounded = 0;
        game->events |= PLATFORMER_EVENT_JUMP;
        input_consume_buffer(&game->input, PLATFORMER_ACTION_JUMP);
    }
    if (input_action_released(&game->input, PLATFORMER_ACTION_JUMP) && game->player_velocity.y < -3.0f) {
        game->player_velocity.y = -3.0f;
    }
    game->player_velocity.y += GRAVITY * FIXED_DT;
    if (game->player_velocity.y > 14.0f) game->player_velocity.y = 14.0f;
    game->previous_player = game->player;
    delta.x = game->player_velocity.x * FIXED_DT;
    delta.y = game->player_velocity.y * FIXED_DT;
    if (physics_move_aabb(&game->map, game->player, delta, game->player.max.y, &moved) != ENGINE_STATUS_OK) {
        return ENGINE_STATUS_FAILURE;
    }
    game->player = moved.box;
    game->grounded = moved.grounded;
    if (moved.hit_y) game->player_velocity.y = 0.0f;
    close_gate(game, delta.x);
    if (game->player.min.x < 0.0f) {
        game->player.min.x = 0.0f;
        game->player.max.x = PLAYER_WIDTH;
    }
    sync_body(game, game->player_entity, &game->player);
    return ENGINE_STATUS_OK;
}

static void resolve_gameplay(PlatformerGame *game)
{
    if (game->enemy_active && aabb_overlap(game->player, game->enemy)) {
        int stomp = game->player_velocity.y > 0.0f &&
                    game->previous_player.max.y <= game->enemy.min.y + 0.20f;
        if (stomp) {
            game->enemy_active = 0;
            game->player_velocity.y = -6.0f;
            game->events |= PLATFORMER_EVENT_STOMP;
        } else {
            game->deaths += 1u;
            game->events |= PLATFORMER_EVENT_DEATH;
            platformer_respawn(game);
            return;
        }
    }
    if (hazard_at(game, &game->player) || game->player.min.y > (float)game->map.height + 1.0f) {
        game->deaths += 1u;
        game->events |= PLATFORMER_EVENT_DEATH;
        platformer_respawn(game);
        return;
    }
    if (!game->checkpoint && game->player.min.x >= CHECKPOINT_X) {
        game->checkpoint = 1;
        game->events |= PLATFORMER_EVENT_CHECKPOINT;
    }
    if (!game->switch_active && game->player.min.x >= SWITCH_X - 1.0f &&
        game->player.min.x <= SWITCH_X + 1.0f &&
        input_action_pressed(&game->input, PLATFORMER_ACTION_INTERACT)) {
        game->switch_active = 1;
        game->events |= PLATFORMER_EVENT_SWITCH;
    }
    if (game->switch_active && !game->completed && game->player.min.x >= EXIT_X) {
        game->completed = 1;
        game->events |= PLATFORMER_EVENT_COMPLETE;
    }
}

EngineStatus ENGINE_CALL platformer_tick(PlatformerGame *game, const InputPhysicalState *physical)
{
    EngineStatus status;
    if (game == NULL || physical == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    game->events = 0u;
    if (game->completed) return ENGINE_STATUS_OK;
    status = input_update(&game->input, physical);
    if (status != ENGINE_STATUS_OK) return status;
    status = update_player(game);
    if (status != ENGINE_STATUS_OK) return status;
    update_enemy(game);
    resolve_gameplay(game);
    game->tick += 1u;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL platformer_save(const PlatformerGame *game, const char *path)
{
    PlatformerSaveState state;
    SaveData save;
    if (game == NULL || path == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    state.checkpoint = (uint32_t)game->checkpoint;
    state.switch_active = (uint32_t)game->switch_active;
    state.enemy_active = (uint32_t)game->enemy_active;
    save.schema_version = PLATFORMER_SAVE_VERSION;
    save.data = &state;
    save.size = sizeof(state);
    return save_write_file(path, &save);
}

EngineStatus ENGINE_CALL platformer_load(PlatformerGame *game, const char *path)
{
    SaveData loaded;
    PlatformerSaveState state;
    EngineStatus status;
    if (game == NULL || path == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    arena_reset(&game->scratch);
    status = save_read_file(path, PLATFORMER_SAVE_VERSION, NULL, 0u, &game->scratch, &loaded);
    if (status != ENGINE_STATUS_OK) return status;
    if (loaded.size != sizeof(state)) return ENGINE_STATUS_VALIDATION_ERROR;
    memcpy(&state, loaded.data, sizeof(state));
    if (state.checkpoint > 1u || state.switch_active > 1u || state.enemy_active > 1u) {
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    game->checkpoint = (int)state.checkpoint;
    game->switch_active = (int)state.switch_active;
    game->enemy_active = (int)state.enemy_active;
    game->completed = 0;
    platformer_respawn(game);
    return ENGINE_STATUS_OK;
}
