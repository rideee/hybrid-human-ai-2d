/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef GAME_DEMO_H
#define GAME_DEMO_H

#include "engine/types.h"
#include <stddef.h>
#include <stdint.h>

typedef struct GameDemoReport {
    uint64_t ticks;
    size_t persistent_bytes;
    size_t scratch_peak_bytes;
    uint32_t draw_calls;
    uint32_t animation_events;
    uint32_t trigger_events;
    double input_seconds;
    double physics_seconds;
    double systems_seconds;
    double render_seconds;
    int save_load_verified;
    int completed;
} GameDemoReport;

EngineStatus game_demo_run(const char *pack_path, const char *save_path, GameDemoReport *report);

#endif
