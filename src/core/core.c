/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/core.h"

#include <string.h>

const char *ENGINE_CALL engine_version(void)
{
    return ENGINE_VERSION_STRING;
}

unsigned int ENGINE_CALL engine_abi_version(void)
{
    return ENGINE_ABI_VERSION;
}

const char *ENGINE_CALL engine_status_string(EngineStatus status)
{
    switch (status) {
    case ENGINE_STATUS_OK:
        return "ok";
    case ENGINE_STATUS_INVALID_ARGUMENT:
        return "invalid argument";
    case ENGINE_STATUS_FAILURE:
        return "failure";
    case ENGINE_STATUS_OUT_OF_MEMORY:
        return "out of memory";
    case ENGINE_STATUS_INVALID_STATE:
        return "invalid state";
    case ENGINE_STATUS_VALIDATION_ERROR:
        return "validation error";
    case ENGINE_STATUS_BUFFER_TOO_SMALL:
        return "buffer too small";
    default:
        return "unknown status";
    }
}

EngineStatus ENGINE_CALL engine_init(EngineContext *ctx, const EngineConfig *config)
{
    EngineStatus status;

    if (ctx == NULL || config == NULL ||
        config->persistent_arena_capacity == 0u ||
        config->level_arena_capacity == 0u ||
        config->scratch_arena_capacity == 0u || config->fixed_delta < 0.0) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    memset(ctx, 0, sizeof(*ctx));
    status = arena_init(&ctx->persistent_arena,
                        config->persistent_arena_capacity);
    if (status != ENGINE_STATUS_OK) {
        return status;
    }

    status = arena_init(&ctx->level_arena, config->level_arena_capacity);
    if (status != ENGINE_STATUS_OK) {
        arena_free(&ctx->persistent_arena);
        return status;
    }

    status = scratch_init(&ctx->scratch_arena,
                          config->scratch_arena_capacity);
    if (status != ENGINE_STATUS_OK) {
        arena_free(&ctx->level_arena);
        arena_free(&ctx->persistent_arena);
        return status;
    }

    ctx->time_source = config->time_source;
    ctx->time_source_user_data = config->time_source_user_data;
    diag_init(&ctx->diagnostics, config->time_source,
              config->time_source_user_data);
    ctx->on_tick = config->on_tick;
    ctx->on_tick_user_data = config->on_tick_user_data;
    ctx->fixed_delta = config->fixed_delta > 0.0
                           ? config->fixed_delta
                           : ENGINE_DEFAULT_FIXED_DELTA;
    ctx->is_running = 1;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL engine_tick(EngineContext *ctx)
{
    DiagScope frame_scope;
    DiagScope systems_scope;

    if (ctx == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (!ctx->is_running || ctx->fixed_delta <= 0.0) {
        return ENGINE_STATUS_INVALID_STATE;
    }

    frame_scope = diag_scope_begin(&ctx->diagnostics, DIAG_SECTION_FRAME);
    scratch_swap(&ctx->scratch_arena);
    systems_scope = diag_scope_begin(&ctx->diagnostics, DIAG_SECTION_SYSTEMS);
    if (ctx->on_tick != NULL) {
        ctx->on_tick(ctx, ctx->on_tick_user_data);
    }
    diag_scope_end(&systems_scope);
    ctx->tick += 1u;
    diag_scope_end(&frame_scope);
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL engine_advance(EngineContext *ctx, size_t *ticks_executed)
{
    double new_time;
    double frame_time;
    size_t count = 0u;
    EngineStatus status;

    if (ctx == NULL || ticks_executed == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    *ticks_executed = 0u;
    if (ctx->time_source == NULL || ctx->fixed_delta <= 0.0) {
        return ENGINE_STATUS_INVALID_STATE;
    }

    new_time = ctx->time_source(ctx->time_source_user_data);
    if (!ctx->clock_started) {
        ctx->current_time = new_time;
        ctx->clock_started = 1;
        return ENGINE_STATUS_OK;
    }

    frame_time = new_time - ctx->current_time;
    ctx->current_time = new_time;
    if (frame_time < 0.0) {
        frame_time = 0.0;
    }
    if (frame_time > ENGINE_MAX_FRAME_TIME) {
        frame_time = ENGINE_MAX_FRAME_TIME;
    }
    ctx->accumulator += frame_time;

    while (ctx->accumulator >= ctx->fixed_delta && ctx->is_running) {
        status = engine_tick(ctx);
        if (status != ENGINE_STATUS_OK) {
            return status;
        }
        ctx->accumulator -= ctx->fixed_delta;
        count += 1u;
    }

    *ticks_executed = count;
    return ENGINE_STATUS_OK;
}

double ENGINE_CALL engine_interpolation_alpha(const EngineContext *ctx)
{
    if (ctx == NULL || ctx->fixed_delta <= 0.0) {
        return 0.0;
    }

    return ctx->accumulator / ctx->fixed_delta;
}

void ENGINE_CALL engine_request_stop(EngineContext *ctx)
{
    if (ctx != NULL) {
        ctx->is_running = 0;
    }
}

int ENGINE_CALL engine_is_running(const EngineContext *ctx)
{
    return ctx != NULL && ctx->is_running;
}

void ENGINE_CALL engine_shutdown(EngineContext *ctx)
{
    if (ctx == NULL) {
        return;
    }

    scratch_free(&ctx->scratch_arena);
    arena_free(&ctx->level_arena);
    arena_free(&ctx->persistent_arena);
    memset(ctx, 0, sizeof(*ctx));
}
