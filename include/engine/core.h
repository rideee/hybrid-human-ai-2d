/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_CORE_H
#define ENGINE_CORE_H

#include "engine/arena.h"
#include "engine/diagnostics.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

#define ENGINE_VERSION_STRING "0.12.0"
#define ENGINE_ABI_VERSION 0u
#define ENGINE_DEFAULT_FIXED_DELTA (1.0 / 60.0)
#define ENGINE_MAX_FRAME_TIME 0.25

typedef struct EngineContext EngineContext;

typedef double (*EngineTimeSource)(void *user_data);
typedef void (*EngineTickCallback)(EngineContext *ctx, void *user_data);

typedef struct EngineConfig {
    size_t persistent_arena_capacity;
    size_t level_arena_capacity;
    size_t scratch_arena_capacity;
    double fixed_delta;
    EngineTimeSource time_source;
    void *time_source_user_data;
    EngineTickCallback on_tick;
    void *on_tick_user_data;
} EngineConfig;

struct EngineContext {
    Arena persistent_arena;
    Arena level_arena;
    ScratchArena scratch_arena;
    Diagnostics diagnostics;
    EngineTimeSource time_source;
    void *time_source_user_data;
    EngineTickCallback on_tick;
    void *on_tick_user_data;
    double accumulator;
    double current_time;
    double fixed_delta;
    uint64_t tick;
    int is_running;
    int clock_started;
};

/* Returns the semantic version of the public engine contract. */
const char *ENGINE_CALL engine_version(void);

/* Returns the ABI generation used to detect incompatible integrations. */
unsigned int ENGINE_CALL engine_abi_version(void);

/* Returns a static, human-readable label for every EngineStatus value. */
const char *ENGINE_CALL engine_status_string(EngineStatus status);

/* Initializes all arenas. fixed_delta=0 selects ENGINE_DEFAULT_FIXED_DELTA. */
EngineStatus ENGINE_CALL engine_init(EngineContext *ctx, const EngineConfig *config);

/* Executes exactly one fixed simulation tick and swaps the scratch buffer. */
EngineStatus ENGINE_CALL engine_tick(EngineContext *ctx);

/* Advances from the injected clock and returns the number of executed ticks. */
EngineStatus ENGINE_CALL engine_advance(EngineContext *ctx, size_t *ticks_executed);

/* Returns the render interpolation factor in the range [0, 1). */
double ENGINE_CALL engine_interpolation_alpha(const EngineContext *ctx);

void ENGINE_CALL engine_request_stop(EngineContext *ctx);
int ENGINE_CALL engine_is_running(const EngineContext *ctx);

/* Releases all owned arenas and resets the complete context. */
void ENGINE_CALL engine_shutdown(EngineContext *ctx);

#endif /* ENGINE_CORE_H */
