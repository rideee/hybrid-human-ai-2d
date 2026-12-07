/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/arena.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int is_power_of_two(size_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

EngineStatus ENGINE_CALL arena_init(Arena *arena, size_t capacity)
{
    if (arena == NULL || capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    memset(arena, 0, sizeof(*arena));
    arena->memory = (unsigned char *)malloc(capacity);
    if (arena->memory == NULL) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }

    arena->capacity = capacity;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL arena_free(Arena *arena)
{
    if (arena == NULL) {
        return;
    }

    free(arena->memory);
    memset(arena, 0, sizeof(*arena));
}

void *ENGINE_CALL arena_alloc(Arena *arena, size_t size, size_t alignment)
{
    uintptr_t current;
    uintptr_t aligned;
    size_t padding;

    if (arena == NULL || arena->memory == NULL || size == 0u ||
        !is_power_of_two(alignment) || arena->offset > arena->capacity) {
        return NULL;
    }

    current = (uintptr_t)arena->memory + arena->offset;
    if (current > UINTPTR_MAX - (alignment - 1u)) {
        return NULL;
    }

    aligned = (current + (alignment - 1u)) & ~((uintptr_t)alignment - 1u);
    padding = (size_t)(aligned - current);
    if (padding > arena->capacity - arena->offset ||
        size > arena->capacity - arena->offset - padding) {
        return NULL;
    }

    arena->offset += padding + size;
    return (void *)aligned;
}

void ENGINE_CALL arena_reset(Arena *arena)
{
    if (arena != NULL) {
        arena->offset = 0u;
    }
}

size_t ENGINE_CALL arena_used(const Arena *arena)
{
    return arena == NULL ? 0u : arena->offset;
}

size_t ENGINE_CALL arena_remaining(const Arena *arena)
{
    if (arena == NULL || arena->offset > arena->capacity) {
        return 0u;
    }

    return arena->capacity - arena->offset;
}

EngineStatus ENGINE_CALL scratch_init(ScratchArena *scratch, size_t capacity)
{
    EngineStatus status;

    if (scratch == NULL || capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    memset(scratch, 0, sizeof(*scratch));
    status = arena_init(&scratch->buffers[0], capacity);
    if (status != ENGINE_STATUS_OK) {
        return status;
    }

    status = arena_init(&scratch->buffers[1], capacity);
    if (status != ENGINE_STATUS_OK) {
        arena_free(&scratch->buffers[0]);
        return status;
    }

    return ENGINE_STATUS_OK;
}

void ENGINE_CALL scratch_free(ScratchArena *scratch)
{
    if (scratch == NULL) {
        return;
    }

    arena_free(&scratch->buffers[0]);
    arena_free(&scratch->buffers[1]);
    memset(scratch, 0, sizeof(*scratch));
}

Arena *ENGINE_CALL scratch_current(ScratchArena *scratch)
{
    if (scratch == NULL || scratch->active_index > 1u) {
        return NULL;
    }

    return &scratch->buffers[scratch->active_index];
}

void *ENGINE_CALL scratch_alloc(ScratchArena *scratch, size_t size, size_t alignment)
{
    return arena_alloc(scratch_current(scratch), size, alignment);
}

void ENGINE_CALL scratch_swap(ScratchArena *scratch)
{
    Arena *next;

    if (scratch == NULL || scratch->active_index > 1u) {
        return;
    }

    scratch->active_index ^= 1u;
    next = &scratch->buffers[scratch->active_index];
    arena_reset(next);
}
