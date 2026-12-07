/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/diagnostics.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static void diag_vlog(Diagnostics *diagnostics,
                      DiagLevel level,
                      const DiagSourceContext *context,
                      const char *file,
                      int line,
                      const char *format,
                      va_list arguments)
{
    DiagLogEntry *entry;
    size_t index;

    if (diagnostics == NULL || format == NULL ||
        level < diagnostics->minimum_level || level < DIAG_LEVEL_TRACE ||
        level > DIAG_LEVEL_ERROR) {
        return;
    }

    index = (size_t)(diagnostics->next_sequence % DIAG_LOG_CAPACITY);
    entry = &diagnostics->entries[index];
    memset(entry, 0, sizeof(*entry));
    entry->sequence = diagnostics->next_sequence;
    entry->level = level;
    entry->file = file;
    entry->line = line;
    entry->context.entity_id = DIAG_ENTITY_NONE;
    if (context != NULL) {
        entry->context = *context;
    }

    (void)vsnprintf(entry->message, sizeof(entry->message), format, arguments);
    entry->message[sizeof(entry->message) - 1u] = '\0';

    if (diagnostics->next_sequence >= DIAG_LOG_CAPACITY) {
        diagnostics->dropped_messages += 1u;
    } else {
        diagnostics->stored_count += 1u;
    }
    diagnostics->next_sequence += 1u;
}

void ENGINE_CALL diag_init(Diagnostics *diagnostics,
                           DiagTimeSource time_source,
                           void *time_source_user_data)
{
    if (diagnostics == NULL) {
        return;
    }

    memset(diagnostics, 0, sizeof(*diagnostics));
    diagnostics->minimum_level = DIAG_LEVEL_TRACE;
    diagnostics->time_source = time_source;
    diagnostics->time_source_user_data = time_source_user_data;
}

void ENGINE_CALL diag_clear_logs(Diagnostics *diagnostics)
{
    if (diagnostics == NULL) {
        return;
    }

    memset(diagnostics->entries, 0, sizeof(diagnostics->entries));
    diagnostics->next_sequence = 0u;
    diagnostics->dropped_messages = 0u;
    diagnostics->stored_count = 0u;
}

void ENGINE_CALL diag_reset_profiling(Diagnostics *diagnostics)
{
    if (diagnostics != NULL) {
        memset(diagnostics->sections, 0, sizeof(diagnostics->sections));
    }
}

void ENGINE_CALL diag_set_minimum_level(Diagnostics *diagnostics,
                                        DiagLevel minimum_level)
{
    if (diagnostics != NULL && minimum_level >= DIAG_LEVEL_TRACE &&
        minimum_level <= DIAG_LEVEL_ERROR) {
        diagnostics->minimum_level = minimum_level;
    }
}

void ENGINE_CALL diag_log(Diagnostics *diagnostics,
                          DiagLevel level,
                          const DiagSourceContext *context,
                          const char *file,
                          int line,
                          const char *format,
                          ...)
{
    va_list arguments;

    va_start(arguments, format);
    diag_vlog(diagnostics, level, context, file, line, format, arguments);
    va_end(arguments);
}

int ENGINE_CALL diag_assert_msg(Diagnostics *diagnostics,
                                int condition,
                                const DiagSourceContext *context,
                                const char *file,
                                int line,
                                const char *format,
                                ...)
{
    va_list arguments;

    if (condition) {
        return 1;
    }

    va_start(arguments, format);
    diag_vlog(diagnostics, DIAG_LEVEL_ERROR, context, file, line, format,
              arguments);
    va_end(arguments);
    return 0;
}

size_t ENGINE_CALL diag_log_count(const Diagnostics *diagnostics)
{
    return diagnostics == NULL ? 0u : diagnostics->stored_count;
}

const DiagLogEntry *ENGINE_CALL diag_log_get(const Diagnostics *diagnostics,
                                             size_t chronological_index)
{
    size_t oldest;

    if (diagnostics == NULL || chronological_index >= diagnostics->stored_count) {
        return NULL;
    }

    oldest = diagnostics->stored_count < DIAG_LOG_CAPACITY
                 ? 0u
                 : (size_t)(diagnostics->next_sequence % DIAG_LOG_CAPACITY);
    return &diagnostics->entries[(oldest + chronological_index) %
                                 DIAG_LOG_CAPACITY];
}

const char *ENGINE_CALL diag_level_name(DiagLevel level)
{
    switch (level) {
    case DIAG_LEVEL_TRACE:
        return "TRACE";
    case DIAG_LEVEL_INFO:
        return "INFO";
    case DIAG_LEVEL_WARN:
        return "WARN";
    case DIAG_LEVEL_ERROR:
        return "ERROR";
    default:
        return "UNKNOWN";
    }
}

const char *ENGINE_CALL diag_section_name(DiagSection section)
{
    switch (section) {
    case DIAG_SECTION_FRAME:
        return "frame";
    case DIAG_SECTION_INPUT:
        return "input";
    case DIAG_SECTION_PHYSICS:
        return "physics";
    case DIAG_SECTION_SYSTEMS:
        return "systems";
    case DIAG_SECTION_RENDER:
        return "render";
    case DIAG_SECTION_EDITOR_UI:
        return "editor_ui";
    default:
        return "unknown";
    }
}

DiagScope ENGINE_CALL diag_scope_begin(Diagnostics *diagnostics,
                                       DiagSection section)
{
    DiagScope scope;

    memset(&scope, 0, sizeof(scope));
    if (diagnostics == NULL || diagnostics->time_source == NULL ||
        section < 0 || section >= DIAG_SECTION_COUNT) {
        return scope;
    }

    scope.diagnostics = diagnostics;
    scope.section = section;
    scope.started_at = diagnostics->time_source(
        diagnostics->time_source_user_data);
    scope.active = 1;
    return scope;
}

void ENGINE_CALL diag_scope_end(DiagScope *scope)
{
    double elapsed;
    DiagSectionStats *stats;

    if (scope == NULL || !scope->active || scope->diagnostics == NULL) {
        return;
    }

    elapsed = scope->diagnostics->time_source(
                  scope->diagnostics->time_source_user_data) -
              scope->started_at;
    if (elapsed < 0.0) {
        elapsed = 0.0;
    }

    stats = &scope->diagnostics->sections[scope->section];
    stats->calls += 1u;
    stats->last_seconds = elapsed;
    stats->total_seconds += elapsed;
    if (elapsed > stats->max_seconds) {
        stats->max_seconds = elapsed;
    }
    scope->active = 0;
}

const DiagSectionStats *ENGINE_CALL diag_stats(const Diagnostics *diagnostics,
                                               DiagSection section)
{
    if (diagnostics == NULL || section < 0 || section >= DIAG_SECTION_COUNT) {
        return NULL;
    }

    return &diagnostics->sections[section];
}
