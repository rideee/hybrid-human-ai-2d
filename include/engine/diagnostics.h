/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_DIAGNOSTICS_H
#define ENGINE_DIAGNOSTICS_H

#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

#define DIAG_LOG_CAPACITY 64u
#define DIAG_MESSAGE_CAPACITY 256u
#define DIAG_ENTITY_NONE UINT32_MAX

typedef enum DiagLevel {
    DIAG_LEVEL_TRACE = 0,
    DIAG_LEVEL_INFO = 1,
    DIAG_LEVEL_WARN = 2,
    DIAG_LEVEL_ERROR = 3
} DiagLevel;

typedef enum DiagSection {
    DIAG_SECTION_FRAME = 0,
    DIAG_SECTION_INPUT = 1,
    DIAG_SECTION_PHYSICS = 2,
    DIAG_SECTION_SYSTEMS = 3,
    DIAG_SECTION_RENDER = 4,
    DIAG_SECTION_EDITOR_UI = 5,
    DIAG_SECTION_COUNT = 6
} DiagSection;

typedef struct DiagSourceContext {
    uint64_t tick;
    uint32_t entity_id;
    int32_t chunk_x;
    int32_t chunk_y;
} DiagSourceContext;

typedef struct DiagLogEntry {
    uint64_t sequence;
    DiagLevel level;
    DiagSourceContext context;
    const char *file;
    int line;
    char message[DIAG_MESSAGE_CAPACITY];
} DiagLogEntry;

typedef struct DiagSectionStats {
    uint64_t calls;
    double last_seconds;
    double total_seconds;
    double max_seconds;
} DiagSectionStats;

typedef double (*DiagTimeSource)(void *user_data);

typedef struct Diagnostics {
    DiagLogEntry entries[DIAG_LOG_CAPACITY];
    uint64_t next_sequence;
    uint64_t dropped_messages;
    size_t stored_count;
    DiagLevel minimum_level;
    DiagSectionStats sections[DIAG_SECTION_COUNT];
    DiagTimeSource time_source;
    void *time_source_user_data;
} Diagnostics;

typedef struct DiagScope {
    Diagnostics *diagnostics;
    DiagSection section;
    double started_at;
    int active;
} DiagScope;

void ENGINE_CALL diag_init(Diagnostics *diagnostics,
                           DiagTimeSource time_source,
                           void *time_source_user_data);
void ENGINE_CALL diag_clear_logs(Diagnostics *diagnostics);
void ENGINE_CALL diag_reset_profiling(Diagnostics *diagnostics);
void ENGINE_CALL diag_set_minimum_level(Diagnostics *diagnostics,
                                        DiagLevel minimum_level);

void ENGINE_CALL diag_log(Diagnostics *diagnostics,
                          DiagLevel level,
                          const DiagSourceContext *context,
                          const char *file,
                          int line,
                          const char *format,
                          ...);

int ENGINE_CALL diag_assert_msg(Diagnostics *diagnostics,
                                int condition,
                                const DiagSourceContext *context,
                                const char *file,
                                int line,
                                const char *format,
                                ...);

size_t ENGINE_CALL diag_log_count(const Diagnostics *diagnostics);
const DiagLogEntry *ENGINE_CALL diag_log_get(const Diagnostics *diagnostics,
                                             size_t chronological_index);
const char *ENGINE_CALL diag_level_name(DiagLevel level);
const char *ENGINE_CALL diag_section_name(DiagSection section);

DiagScope ENGINE_CALL diag_scope_begin(Diagnostics *diagnostics,
                                       DiagSection section);
void ENGINE_CALL diag_scope_end(DiagScope *scope);
const DiagSectionStats *ENGINE_CALL diag_stats(const Diagnostics *diagnostics,
                                               DiagSection section);

#define DIAG_LOG(diagnostics, level, ...)                                     \
    diag_log((diagnostics), (level), NULL, __FILE__, __LINE__, __VA_ARGS__)

#define DIAG_LOG_CONTEXT(diagnostics, level, context, ...)                    \
    diag_log((diagnostics), (level), (context), __FILE__, __LINE__, __VA_ARGS__)

#define DIAG_ASSERT(diagnostics, condition, ...)                              \
    diag_assert_msg((diagnostics), (condition), NULL, __FILE__, __LINE__,      \
                    __VA_ARGS__)

#endif /* ENGINE_DIAGNOSTICS_H */
