/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/core.h"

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
    default:
        return "unknown status";
    }
}
