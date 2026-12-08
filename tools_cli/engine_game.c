/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "demo.h"
#include "engine/core.h"

#include <stdio.h>
#include <string.h>

static const char *compiler_name(void)
{
#if defined(_MSC_VER)
    return "MSVC";
#elif defined(__clang__)
    return "Clang";
#elif defined(__GNUC__)
    return "GCC";
#else
    return "unknown";
#endif
}

int main(int argc, char **argv)
{
    GameDemoReport report;
    EngineStatus status;
    FILE *output = stdout;
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: engine_game --pack <archive.hha> [report.json]\n");
        return 2;
    }
    if (strcmp(argv[1], "--pack") != 0) {
        fprintf(stderr, "Release requires --pack; loose development assets are not accepted.\n");
        return 2;
    }
    status = game_demo_run(argv[2], "engine_game_demo.sav", &report);
    if (argc == 4) {
        output = fopen(argv[3], "wb");
        if (output == NULL) return 1;
    }
    fprintf(output,
        "{\n"
        "  \"animation_events\": %u,\n"
        "  \"completed\": %s,\n"
        "  \"compiler\": \"%s\",\n"
        "  \"developer\": %d,\n"
        "  \"draw_calls\": %u,\n"
        "  \"editor\": false,\n"
        "  \"hot_reload\": false,\n"
        "  \"persistent_bytes\": %llu,\n"
        "  \"phase_seconds\": {\n"
        "    \"input\": %.9f,\n"
        "    \"physics\": %.9f,\n"
        "    \"render\": %.9f,\n"
        "    \"systems\": %.9f\n"
        "  },\n"
        "  \"save_load_verified\": %s,\n"
        "  \"scratch_peak_bytes\": %llu,\n"
        "  \"ticks\": %llu,\n"
        "  \"trigger_events\": %u,\n"
        "  \"version\": \"%s\"\n"
        "}\n",
        report.animation_events, report.completed ? "true" : "false", compiler_name(),
#if defined(DEVELOPER) && DEVELOPER == 1
        1,
#else
        0,
#endif
        report.draw_calls, (unsigned long long)report.persistent_bytes,
        report.input_seconds, report.physics_seconds, report.render_seconds, report.systems_seconds,
        report.save_load_verified ? "true" : "false", (unsigned long long)report.scratch_peak_bytes,
        (unsigned long long)report.ticks, report.trigger_events, engine_version());
    if (output != stdout && fclose(output) != 0) return 1;
    remove("engine_game_demo.sav");
    return status == ENGINE_STATUS_OK ? 0 : 1;
}
