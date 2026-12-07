/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/core.h"

#include <stdio.h>
#include <string.h>

static int run_self_test(void)
{
    if (engine_version() == NULL || engine_version()[0] == '\0') {
        fputs("SELF-TEST FAILED: engine version is empty\n", stderr);
        return 1;
    }

    if (engine_abi_version() != ENGINE_ABI_VERSION) {
        fputs("SELF-TEST FAILED: ABI version mismatch\n", stderr);
        return 1;
    }

    if (strcmp(engine_status_string(ENGINE_STATUS_OK), "ok") != 0) {
        fputs("SELF-TEST FAILED: invalid OK status label\n", stderr);
        return 1;
    }

    if (strcmp(engine_status_string(ENGINE_STATUS_INVALID_ARGUMENT),
               "invalid argument") != 0) {
        fputs("SELF-TEST FAILED: invalid argument status label\n", stderr);
        return 1;
    }

    if (strcmp(engine_status_string((EngineStatus)255), "unknown status") != 0) {
        fputs("SELF-TEST FAILED: unknown status was not handled\n", stderr);
        return 1;
    }

    puts("SELF-TEST PASSED: core contract is consistent");
    return 0;
}

static void print_usage(const char *program_name)
{
    printf("Usage: %s [--self-test | --version | --help]\n", program_name);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        print_usage(argv[0]);
        return 2;
    }

    if (strcmp(argv[1], "--self-test") == 0) {
        return run_self_test();
    }

    if (strcmp(argv[1], "--version") == 0) {
        printf("engine_headless %s (ABI %u)\n",
               engine_version(), engine_abi_version());
        return 0;
    }

    if (strcmp(argv[1], "--help") == 0) {
        print_usage(argv[0]);
        return 0;
    }

    fprintf(stderr, "Unknown option: %s\n", argv[1]);
    print_usage(argv[0]);
    return 2;
}
