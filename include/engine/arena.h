/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_ARENA_H
#define ENGINE_ARENA_H

#include "engine/types.h"

#include <stddef.h>

typedef struct Arena {
    unsigned char *memory;
    size_t capacity;
    size_t offset;
} Arena;

typedef struct ScratchArena {
    Arena buffers[2];
    unsigned int active_index;
} ScratchArena;

/* Allocates one owned buffer. Call arena_free() with the same structure. */
EngineStatus ENGINE_CALL arena_init(Arena *arena, size_t capacity);

/* Releases the owned buffer and resets all fields to zero. NULL is ignored. */
void ENGINE_CALL arena_free(Arena *arena);

/* Allocates from the buffer. Alignment must be a nonzero power of two. */
void *ENGINE_CALL arena_alloc(Arena *arena, size_t size, size_t alignment);

/* Invalidates all allocations and resets the offset without releasing memory. */
void ENGINE_CALL arena_reset(Arena *arena);

size_t ENGINE_CALL arena_used(const Arena *arena);
size_t ENGINE_CALL arena_remaining(const Arena *arena);

/* Initializes two independent frame buffers with the same capacity. */
EngineStatus ENGINE_CALL scratch_init(ScratchArena *scratch, size_t capacity);
void ENGINE_CALL scratch_free(ScratchArena *scratch);

/* Returns the buffer used until the next scratch_swap(). */
Arena *ENGINE_CALL scratch_current(ScratchArena *scratch);
void *ENGINE_CALL scratch_alloc(ScratchArena *scratch, size_t size, size_t alignment);

/* Switches buffers and resets the new active buffer. No heap allocation occurs. */
void ENGINE_CALL scratch_swap(ScratchArena *scratch);

#endif /* ENGINE_ARENA_H */
