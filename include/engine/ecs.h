/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_ECS_H
#define ENGINE_ECS_H

#include "engine/arena.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

#define ECS_ENTITY_INDEX_MASK 0x000FFFFFu
#define ECS_ENTITY_GENERATION_MASK 0x00000FFFu
#define ECS_ENTITY_GENERATION_SHIFT 20u
#define ECS_INVALID_ENTITY 0u

typedef uint32_t Entity;

typedef struct EcsComponentPool {
    uint32_t component_id;
    size_t component_size;
    size_t component_alignment;
    uint32_t capacity;
    uint32_t dense_count;
    uint32_t *sparse;
    Entity *dense_entities;
    unsigned char *dense_components;
} EcsComponentPool;

typedef struct Ecs {
    Arena *arena;
    uint32_t entity_capacity;
    uint32_t pool_capacity;
    uint32_t pool_count;
    uint32_t next_entity_index;
    uint32_t free_count;
    uint32_t *generations;
    Entity *free_entities;
    EcsComponentPool *pools;
} Ecs;

/* Allocates all ECS storage from arena; no later operation uses the heap. */
EngineStatus ENGINE_CALL ecs_init(Ecs *ecs,
                                  Arena *arena,
                                  uint32_t entity_capacity,
                                  uint32_t pool_capacity);

Entity ENGINE_CALL ecs_create_entity(Ecs *ecs);
EngineStatus ENGINE_CALL ecs_destroy_entity(Ecs *ecs, Entity entity);
int ENGINE_CALL ecs_entity_alive(const Ecs *ecs, Entity entity);

EngineStatus ENGINE_CALL ecs_register_component(Ecs *ecs,
                                                uint32_t component_id,
                                                size_t component_size,
                                                size_t component_alignment);
EngineStatus ENGINE_CALL ecs_add_component(Ecs *ecs,
                                           Entity entity,
                                           uint32_t component_id,
                                           const void *component);
void *ENGINE_CALL ecs_get_component(const Ecs *ecs,
                                    Entity entity,
                                    uint32_t component_id);
int ENGINE_CALL ecs_has_component(const Ecs *ecs,
                                  Entity entity,
                                  uint32_t component_id);
EngineStatus ENGINE_CALL ecs_remove_component(Ecs *ecs,
                                              Entity entity,
                                              uint32_t component_id);

uint32_t ENGINE_CALL ecs_entity_index(Entity entity);
uint32_t ENGINE_CALL ecs_entity_generation(Entity entity);
uint32_t ENGINE_CALL ecs_component_count(const Ecs *ecs, uint32_t component_id);

#endif /* ENGINE_ECS_H */
