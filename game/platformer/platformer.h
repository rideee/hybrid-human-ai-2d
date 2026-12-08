/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef GAME_PLATFORMER_H
#define GAME_PLATFORMER_H

#include "engine/ecs.h"
#include "engine/input.h"
#include "engine/physics.h"
#include "engine/save.h"

#define PLATFORMER_SAVE_VERSION 1u
#define PLATFORMER_COMPONENT_BODY 1u
#define PLATFORMER_EVENT_JUMP 1u
#define PLATFORMER_EVENT_STOMP 2u
#define PLATFORMER_EVENT_SWITCH 4u
#define PLATFORMER_EVENT_CHECKPOINT 8u
#define PLATFORMER_EVENT_DEATH 16u
#define PLATFORMER_EVENT_COMPLETE 32u

typedef enum PlatformerAction {
    PLATFORMER_ACTION_LEFT = 0,
    PLATFORMER_ACTION_RIGHT = 1,
    PLATFORMER_ACTION_JUMP = 2,
    PLATFORMER_ACTION_INTERACT = 3
} PlatformerAction;

typedef struct PlatformerSaveState {
    uint32_t checkpoint;
    uint32_t switch_active;
    uint32_t enemy_active;
} PlatformerSaveState;

typedef struct PlatformerGame {
    Arena arena;
    Arena scratch;
    Tilemap map;
    Ecs ecs;
    Entity player_entity;
    Entity enemy_entity;
    InputState input;
    Aabb player;
    Aabb previous_player;
    Aabb enemy;
    Vector2 player_velocity;
    float enemy_direction;
    uint64_t tick;
    uint32_t deaths;
    uint32_t events;
    int grounded;
    int enemy_active;
    int checkpoint;
    int switch_active;
    int completed;
} PlatformerGame;

void ENGINE_CALL platformer_input_map(InputActionMap *map);
EngineStatus ENGINE_CALL platformer_init(PlatformerGame *game, const char *map_json, size_t map_size);
void ENGINE_CALL platformer_shutdown(PlatformerGame *game);
EngineStatus ENGINE_CALL platformer_tick(PlatformerGame *game, const InputPhysicalState *physical);
void ENGINE_CALL platformer_respawn(PlatformerGame *game);
EngineStatus ENGINE_CALL platformer_save(const PlatformerGame *game, const char *path);
EngineStatus ENGINE_CALL platformer_load(PlatformerGame *game, const char *path);

#endif /* GAME_PLATFORMER_H */
