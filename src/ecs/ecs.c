/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/ecs.h"

#include <string.h>

static int is_power_of_two(size_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static EcsComponentPool *find_pool(Ecs *ecs, uint32_t component_id)
{
    uint32_t index;

    if (ecs == NULL) {
        return NULL;
    }
    for (index = 0u; index < ecs->pool_count; ++index) {
        if (ecs->pools[index].component_id == component_id) {
            return &ecs->pools[index];
        }
    }
    return NULL;
}

static const EcsComponentPool *find_pool_const(const Ecs *ecs,
                                               uint32_t component_id)
{
    return find_pool((Ecs *)ecs, component_id);
}

static void remove_from_pool(EcsComponentPool *pool, uint32_t entity_index)
{
    uint32_t dense_index = pool->sparse[entity_index] - 1u;
    uint32_t last_index = pool->dense_count - 1u;
    Entity moved;

    if (dense_index != last_index) {
        moved = pool->dense_entities[last_index];
        pool->dense_entities[dense_index] = moved;
        memcpy(pool->dense_components + (size_t)dense_index * pool->component_size,
               pool->dense_components + (size_t)last_index * pool->component_size,
               pool->component_size);
        pool->sparse[ecs_entity_index(moved)] = dense_index + 1u;
    }
    pool->sparse[entity_index] = 0u;
    pool->dense_count -= 1u;
}

EngineStatus ENGINE_CALL ecs_init(Ecs *ecs,
                                  Arena *arena,
                                  uint32_t entity_capacity,
                                  uint32_t pool_capacity)
{
    size_t mark;

    if (ecs == NULL || arena == NULL || entity_capacity == 0u ||
        entity_capacity > ECS_ENTITY_INDEX_MASK || pool_capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    memset(ecs, 0, sizeof(*ecs));
    mark = arena->offset;
    ecs->generations = (uint32_t *)arena_alloc(
        arena, (size_t)entity_capacity * sizeof(*ecs->generations),
        _Alignof(uint32_t));
    ecs->free_entities = (Entity *)arena_alloc(
        arena, (size_t)entity_capacity * sizeof(*ecs->free_entities),
        _Alignof(Entity));
    ecs->pools = (EcsComponentPool *)arena_alloc(
        arena, (size_t)pool_capacity * sizeof(*ecs->pools),
        _Alignof(EcsComponentPool));
    if (ecs->generations == NULL || ecs->free_entities == NULL ||
        ecs->pools == NULL) {
        arena->offset = mark;
        memset(ecs, 0, sizeof(*ecs));
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }

    memset(ecs->generations, 0,
           (size_t)entity_capacity * sizeof(*ecs->generations));
    memset(ecs->free_entities, 0,
           (size_t)entity_capacity * sizeof(*ecs->free_entities));
    memset(ecs->pools, 0, (size_t)pool_capacity * sizeof(*ecs->pools));
    ecs->arena = arena;
    ecs->entity_capacity = entity_capacity;
    ecs->pool_capacity = pool_capacity;
    return ENGINE_STATUS_OK;
}

Entity ENGINE_CALL ecs_create_entity(Ecs *ecs)
{
    uint32_t index;

    if (ecs == NULL) {
        return ECS_INVALID_ENTITY;
    }

    if (ecs->free_count > 0u) {
        ecs->free_count -= 1u;
        index = ecs_entity_index(ecs->free_entities[ecs->free_count]);
    } else {
        if (ecs->next_entity_index >= ecs->entity_capacity) {
            return ECS_INVALID_ENTITY;
        }
        index = ecs->next_entity_index;
        ecs->next_entity_index += 1u;
    }

    if (ecs->generations[index] == 0u) {
        ecs->generations[index] = 1u;
    }
    return index | (ecs->generations[index] << ECS_ENTITY_GENERATION_SHIFT);
}

EngineStatus ENGINE_CALL ecs_destroy_entity(Ecs *ecs, Entity entity)
{
    uint32_t index;
    uint32_t pool_index;

    if (!ecs_entity_alive(ecs, entity)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    index = ecs_entity_index(entity);
    for (pool_index = 0u; pool_index < ecs->pool_count; ++pool_index) {
        EcsComponentPool *pool = &ecs->pools[pool_index];
        if (pool->sparse[index] != 0u) {
            remove_from_pool(pool, index);
        }
    }

    ecs->generations[index] =
        (ecs->generations[index] + 1u) & ECS_ENTITY_GENERATION_MASK;
    if (ecs->generations[index] == 0u) {
        ecs->generations[index] = 1u;
    }
    ecs->free_entities[ecs->free_count] = entity;
    ecs->free_count += 1u;
    return ENGINE_STATUS_OK;
}

int ENGINE_CALL ecs_entity_alive(const Ecs *ecs, Entity entity)
{
    uint32_t index = ecs_entity_index(entity);
    uint32_t generation = ecs_entity_generation(entity);

    return ecs != NULL && entity != ECS_INVALID_ENTITY && generation != 0u &&
           index < ecs->next_entity_index &&
           ecs->generations[index] == generation;
}

EngineStatus ENGINE_CALL ecs_register_component(Ecs *ecs,
                                                uint32_t component_id,
                                                size_t component_size,
                                                size_t component_alignment)
{
    EcsComponentPool *pool;
    size_t mark;

    if (ecs == NULL || component_id == 0u || component_size == 0u ||
        !is_power_of_two(component_alignment) ||
        component_size > SIZE_MAX / ecs->entity_capacity) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (find_pool(ecs, component_id) != NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (ecs->pool_count >= ecs->pool_capacity) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }

    mark = ecs->arena->offset;
    pool = &ecs->pools[ecs->pool_count];
    memset(pool, 0, sizeof(*pool));
    pool->sparse = (uint32_t *)arena_alloc(
        ecs->arena, (size_t)ecs->entity_capacity * sizeof(*pool->sparse),
        _Alignof(uint32_t));
    pool->dense_entities = (Entity *)arena_alloc(
        ecs->arena, (size_t)ecs->entity_capacity * sizeof(*pool->dense_entities),
        _Alignof(Entity));
    pool->dense_components = (unsigned char *)arena_alloc(
        ecs->arena, (size_t)ecs->entity_capacity * component_size,
        component_alignment);
    if (pool->sparse == NULL || pool->dense_entities == NULL ||
        pool->dense_components == NULL) {
        ecs->arena->offset = mark;
        memset(pool, 0, sizeof(*pool));
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }

    memset(pool->sparse, 0,
           (size_t)ecs->entity_capacity * sizeof(*pool->sparse));
    pool->component_id = component_id;
    pool->component_size = component_size;
    pool->component_alignment = component_alignment;
    pool->capacity = ecs->entity_capacity;
    ecs->pool_count += 1u;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL ecs_add_component(Ecs *ecs,
                                           Entity entity,
                                           uint32_t component_id,
                                           const void *component)
{
    EcsComponentPool *pool;
    uint32_t entity_index;
    uint32_t dense_index;

    if (component == NULL || !ecs_entity_alive(ecs, entity)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    pool = find_pool(ecs, component_id);
    if (pool == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    entity_index = ecs_entity_index(entity);
    if (pool->sparse[entity_index] != 0u) {
        return ENGINE_STATUS_INVALID_STATE;
    }
    if (pool->dense_count >= pool->capacity) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }

    dense_index = pool->dense_count;
    pool->dense_entities[dense_index] = entity;
    memcpy(pool->dense_components + (size_t)dense_index * pool->component_size,
           component, pool->component_size);
    pool->sparse[entity_index] = dense_index + 1u;
    pool->dense_count += 1u;
    return ENGINE_STATUS_OK;
}

void *ENGINE_CALL ecs_get_component(const Ecs *ecs,
                                    Entity entity,
                                    uint32_t component_id)
{
    const EcsComponentPool *pool;
    uint32_t entity_index;
    uint32_t dense_index;

    if (!ecs_entity_alive(ecs, entity)) {
        return NULL;
    }
    pool = find_pool_const(ecs, component_id);
    if (pool == NULL) {
        return NULL;
    }

    entity_index = ecs_entity_index(entity);
    if (pool->sparse[entity_index] == 0u) {
        return NULL;
    }
    dense_index = pool->sparse[entity_index] - 1u;
    if (dense_index >= pool->dense_count ||
        pool->dense_entities[dense_index] != entity) {
        return NULL;
    }
    return pool->dense_components + (size_t)dense_index * pool->component_size;
}

int ENGINE_CALL ecs_has_component(const Ecs *ecs,
                                  Entity entity,
                                  uint32_t component_id)
{
    return ecs_get_component(ecs, entity, component_id) != NULL;
}

EngineStatus ENGINE_CALL ecs_remove_component(Ecs *ecs,
                                              Entity entity,
                                              uint32_t component_id)
{
    EcsComponentPool *pool;
    uint32_t entity_index;

    if (!ecs_entity_alive(ecs, entity)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    pool = find_pool(ecs, component_id);
    if (pool == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    entity_index = ecs_entity_index(entity);
    if (pool->sparse[entity_index] == 0u) {
        return ENGINE_STATUS_INVALID_STATE;
    }
    remove_from_pool(pool, entity_index);
    return ENGINE_STATUS_OK;
}

uint32_t ENGINE_CALL ecs_entity_index(Entity entity)
{
    return entity & ECS_ENTITY_INDEX_MASK;
}

uint32_t ENGINE_CALL ecs_entity_generation(Entity entity)
{
    return (entity >> ECS_ENTITY_GENERATION_SHIFT) & ECS_ENTITY_GENERATION_MASK;
}

uint32_t ENGINE_CALL ecs_component_count(const Ecs *ecs, uint32_t component_id)
{
    const EcsComponentPool *pool = find_pool_const(ecs, component_id);
    return pool == NULL ? 0u : pool->dense_count;
}
