/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/arena.h"
#include "engine/core.h"

#include <stdint.h>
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

typedef struct SimulationState {
    uint64_t ticks;
    uint64_t checksum;
    int allocation_failed;
} SimulationState;

typedef struct ManualClock {
    double now;
} ManualClock;

static double manual_now(void *user_data)
{
    ManualClock *clock = (ManualClock *)user_data;
    return clock->now;
}

static void simulate_tick(EngineContext *ctx, void *user_data)
{
    SimulationState *state = (SimulationState *)user_data;
    unsigned char *temporary =
        (unsigned char *)scratch_alloc(&ctx->scratch_arena, 64u, 8u);

    if (temporary == NULL) {
        state->allocation_failed = 1;
        return;
    }

    temporary[0] = (unsigned char)(ctx->tick & 0xFFu);
    state->ticks += 1u;
    state->checksum = state->checksum * 1099511628211ULL + ctx->tick;
}

static EngineConfig make_config(SimulationState *state)
{
    EngineConfig config;

    memset(&config, 0, sizeof(config));
    config.persistent_arena_capacity = 4096u;
    config.level_arena_capacity = 8192u;
    config.scratch_arena_capacity = 1024u;
    config.on_tick = simulate_tick;
    config.on_tick_user_data = state;
    return config;
}

static int test_arena_contract(void)
{
    Arena arena = {0};
    unsigned char *value;

    CHECK(arena_init(NULL, 256u) == ENGINE_STATUS_INVALID_ARGUMENT);
    CHECK(arena_init(&arena, 0u) == ENGINE_STATUS_INVALID_ARGUMENT);
    CHECK(arena_init(&arena, 256u) == ENGINE_STATUS_OK);
    CHECK(arena_used(&arena) == 0u);
    CHECK(arena_remaining(&arena) == 256u);

    value = (unsigned char *)arena_alloc(&arena, 7u, 16u);
    CHECK(value != NULL);
    CHECK(((uintptr_t)value & 15u) == 0u);
    memset(value, 0xA5, 7u);
    CHECK(arena_used(&arena) >= 7u);
    CHECK(arena_alloc(&arena, 1u, 3u) == NULL);
    CHECK(arena_alloc(&arena, 0u, 8u) == NULL);
    CHECK(arena_alloc(&arena, 1024u, 8u) == NULL);

    arena_reset(&arena);
    CHECK(arena_used(&arena) == 0u);
    CHECK(arena_remaining(&arena) == 256u);
    CHECK(arena_alloc(&arena, 32u, 8u) != NULL);
    arena_free(&arena);
    CHECK(arena.memory == NULL);
    CHECK(arena.capacity == 0u);
    CHECK(arena_used(&arena) == 0u);
    return 0;
}

static int test_scratch_contract(void)
{
    ScratchArena scratch = {0};
    Arena *first;
    Arena *second;

    CHECK(scratch_init(&scratch, 128u) == ENGINE_STATUS_OK);
    first = scratch_current(&scratch);
    CHECK(first != NULL);
    CHECK(scratch_alloc(&scratch, 32u, 8u) != NULL);
    CHECK(arena_used(first) == 32u);

    scratch_swap(&scratch);
    second = scratch_current(&scratch);
    CHECK(second != NULL);
    CHECK(second != first);
    CHECK(arena_used(second) == 0u);
    CHECK(scratch_alloc(&scratch, 16u, 8u) != NULL);

    scratch_swap(&scratch);
    CHECK(scratch_current(&scratch) == first);
    CHECK(arena_used(first) == 0u);
    scratch_free(&scratch);
    CHECK(scratch_current(&scratch) != NULL);
    CHECK(scratch.buffers[0].memory == NULL);
    CHECK(scratch.buffers[1].memory == NULL);
    return 0;
}

static int test_thousand_ticks(void)
{
    EngineContext ctx;
    EngineConfig config;
    SimulationState state = {0};
    unsigned int index;

    config = make_config(&state);
    CHECK(engine_init(&ctx, &config) == ENGINE_STATUS_OK);
    CHECK(engine_is_running(&ctx));

    for (index = 0u; index < 1000u; ++index) {
        CHECK(engine_tick(&ctx) == ENGINE_STATUS_OK);
        CHECK(!state.allocation_failed);
        CHECK(arena_used(scratch_current(&ctx.scratch_arena)) == 64u);
        CHECK(arena_used(&ctx.persistent_arena) == 0u);
        CHECK(arena_used(&ctx.level_arena) == 0u);
    }

    CHECK(ctx.tick == 1000u);
    CHECK(state.ticks == 1000u);
    engine_request_stop(&ctx);
    CHECK(!engine_is_running(&ctx));
    CHECK(engine_tick(&ctx) == ENGINE_STATUS_INVALID_STATE);
    engine_shutdown(&ctx);
    CHECK(ctx.persistent_arena.memory == NULL);
    CHECK(ctx.level_arena.memory == NULL);
    CHECK(ctx.tick == 0u);
    return 0;
}

static int test_clock_and_interpolation(void)
{
    EngineContext ctx;
    EngineConfig config;
    SimulationState state = {0};
    ManualClock clock = {0};
    size_t ticks = 99u;

    config = make_config(&state);
    config.time_source = manual_now;
    config.time_source_user_data = &clock;
    CHECK(engine_init(&ctx, &config) == ENGINE_STATUS_OK);
    CHECK(engine_advance(&ctx, &ticks) == ENGINE_STATUS_OK);
    CHECK(ticks == 0u);

    clock.now = 1.0;
    CHECK(engine_advance(&ctx, &ticks) == ENGINE_STATUS_OK);
    CHECK(ticks == 15u);
    CHECK(ctx.tick == 15u);
    CHECK(engine_interpolation_alpha(&ctx) >= 0.0);
    CHECK(engine_interpolation_alpha(&ctx) < 1.0);

    clock.now = -10.0;
    CHECK(engine_advance(&ctx, &ticks) == ENGINE_STATUS_OK);
    CHECK(ticks == 0u);
    CHECK(ctx.tick == 15u);
    engine_shutdown(&ctx);
    return 0;
}

static int test_deterministic_replay(void)
{
    EngineContext first;
    EngineContext second;
    EngineConfig first_config;
    EngineConfig second_config;
    SimulationState first_state = {0};
    SimulationState second_state = {0};
    unsigned int index;

    first_config = make_config(&first_state);
    second_config = make_config(&second_state);
    CHECK(engine_init(&first, &first_config) == ENGINE_STATUS_OK);
    CHECK(engine_init(&second, &second_config) == ENGINE_STATUS_OK);

    for (index = 0u; index < 600u; ++index) {
        CHECK(engine_tick(&first) == ENGINE_STATUS_OK);
        CHECK(engine_tick(&second) == ENGINE_STATUS_OK);
    }

    CHECK(first.tick == second.tick);
    CHECK(first_state.ticks == second_state.ticks);
    CHECK(first_state.checksum == second_state.checksum);
    CHECK(first.accumulator == second.accumulator);
    engine_shutdown(&first);
    engine_shutdown(&second);
    return 0;
}

int main(void)
{
    CHECK(test_arena_contract() == 0);
    CHECK(test_scratch_contract() == 0);
    CHECK(test_thousand_ticks() == 0);
    CHECK(test_clock_and_interpolation() == 0);
    CHECK(test_deterministic_replay() == 0);

    puts("MEMORY TESTS PASSED: arenas, scratch swap, 1000 ticks, clock clamp, deterministic replay");
    return 0;
}
