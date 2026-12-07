/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/core.h"
#include "engine/diagnostics.h"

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

typedef struct TestClock {
    double now;
} TestClock;

static double test_now(void *user_data)
{
    return ((TestClock *)user_data)->now;
}

static int test_ring_and_context(void)
{
    Diagnostics diagnostics;
    DiagSourceContext context;
    const DiagLogEntry *entry;
    unsigned int index;

    diag_init(&diagnostics, NULL, NULL);
    memset(&context, 0, sizeof(context));
    context.tick = 42u;
    context.entity_id = 77u;
    context.chunk_x = -3;
    context.chunk_y = 9;

    for (index = 0u; index < 70u; ++index) {
        DIAG_LOG_CONTEXT(&diagnostics, DIAG_LEVEL_INFO, &context,
                         "message %u", index);
    }

    CHECK(diag_log_count(&diagnostics) == DIAG_LOG_CAPACITY);
    CHECK(diagnostics.dropped_messages == 6u);
    entry = diag_log_get(&diagnostics, 0u);
    CHECK(entry != NULL);
    CHECK(entry->sequence == 6u);
    CHECK(strcmp(entry->message, "message 6") == 0);
    CHECK(entry->context.tick == 42u);
    CHECK(entry->context.entity_id == 77u);
    CHECK(entry->context.chunk_x == -3);
    CHECK(entry->context.chunk_y == 9);
    CHECK(entry->file != NULL);
    CHECK(entry->line > 0);
    CHECK(strcmp(diag_level_name(entry->level), "INFO") == 0);

    entry = diag_log_get(&diagnostics, DIAG_LOG_CAPACITY - 1u);
    CHECK(entry != NULL);
    CHECK(entry->sequence == 69u);
    CHECK(strcmp(entry->message, "message 69") == 0);
    CHECK(diag_log_get(&diagnostics, DIAG_LOG_CAPACITY) == NULL);

    diag_set_minimum_level(&diagnostics, DIAG_LEVEL_WARN);
    DIAG_LOG(&diagnostics, DIAG_LEVEL_INFO, "filtered");
    CHECK(diag_log_count(&diagnostics) == DIAG_LOG_CAPACITY);
    CHECK(diagnostics.next_sequence == 70u);
    DIAG_LOG(&diagnostics, DIAG_LEVEL_WARN, "visible warning");
    CHECK(diagnostics.next_sequence == 71u);

    CHECK(DIAG_ASSERT(&diagnostics, 1, "must not log"));
    CHECK(diagnostics.next_sequence == 71u);
    CHECK(!DIAG_ASSERT(&diagnostics, 0, "assertion value %d", 5));
    entry = diag_log_get(&diagnostics, diag_log_count(&diagnostics) - 1u);
    CHECK(entry != NULL);
    CHECK(entry->level == DIAG_LEVEL_ERROR);
    CHECK(strcmp(entry->message, "assertion value 5") == 0);

    diag_clear_logs(&diagnostics);
    CHECK(diag_log_count(&diagnostics) == 0u);
    CHECK(diagnostics.dropped_messages == 0u);
    CHECK(diagnostics.next_sequence == 0u);
    return 0;
}

static int test_profiling_sections(void)
{
    Diagnostics diagnostics;
    TestClock clock = {0};
    DiagScope scope;
    const DiagSectionStats *stats;

    diag_init(&diagnostics, test_now, &clock);
    scope = diag_scope_begin(&diagnostics, DIAG_SECTION_PHYSICS);
    CHECK(scope.active);
    clock.now = 0.125;
    diag_scope_end(&scope);
    diag_scope_end(&scope);

    stats = diag_stats(&diagnostics, DIAG_SECTION_PHYSICS);
    CHECK(stats != NULL);
    CHECK(stats->calls == 1u);
    CHECK(stats->last_seconds == 0.125);
    CHECK(stats->total_seconds == 0.125);
    CHECK(stats->max_seconds == 0.125);
    CHECK(strcmp(diag_section_name(DIAG_SECTION_PHYSICS), "physics") == 0);

    scope = diag_scope_begin(&diagnostics, DIAG_SECTION_PHYSICS);
    clock.now = 0.100;
    diag_scope_end(&scope);
    CHECK(stats->calls == 2u);
    CHECK(stats->last_seconds == 0.0);
    CHECK(stats->total_seconds == 0.125);

    diag_reset_profiling(&diagnostics);
    CHECK(stats->calls == 0u);
    CHECK(diag_stats(&diagnostics, DIAG_SECTION_COUNT) == NULL);
    CHECK(diag_scope_begin(&diagnostics, DIAG_SECTION_RENDER).active);
    return 0;
}

static void timed_tick(EngineContext *ctx, void *user_data)
{
    TestClock *clock = (TestClock *)user_data;
    (void)ctx;
    clock->now += 0.001;
}

static int test_engine_integration(void)
{
    EngineContext ctx;
    EngineConfig config;
    TestClock clock = {0};
    const DiagSectionStats *systems;
    const DiagSectionStats *frame;

    memset(&config, 0, sizeof(config));
    config.persistent_arena_capacity = 1024u;
    config.level_arena_capacity = 1024u;
    config.scratch_arena_capacity = 512u;
    config.time_source = test_now;
    config.time_source_user_data = &clock;
    config.on_tick = timed_tick;
    config.on_tick_user_data = &clock;

    CHECK(engine_init(&ctx, &config) == ENGINE_STATUS_OK);
    CHECK(engine_tick(&ctx) == ENGINE_STATUS_OK);
    systems = diag_stats(&ctx.diagnostics, DIAG_SECTION_SYSTEMS);
    frame = diag_stats(&ctx.diagnostics, DIAG_SECTION_FRAME);
    CHECK(systems->calls == 1u);
    CHECK(frame->calls == 1u);
    CHECK(systems->total_seconds == 0.001);
    CHECK(frame->total_seconds == 0.001);
    CHECK(ctx.tick == 1u);
    engine_shutdown(&ctx);
    return 0;
}

int main(void)
{
    CHECK(test_ring_and_context() == 0);
    CHECK(test_profiling_sections() == 0);
    CHECK(test_engine_integration() == 0);

    puts("DIAGNOSTICS TESTS PASSED: ring, context, filtering, assertions, profiling, engine integration");
    return 0;
}
