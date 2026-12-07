/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_CORE_H
#define ENGINE_CORE_H

#ifdef _MSC_VER
#define ENGINE_CALL __cdecl
#else
#define ENGINE_CALL
#endif

#define ENGINE_VERSION_STRING "0.1.0"
#define ENGINE_ABI_VERSION 0u

typedef enum EngineStatus {
    ENGINE_STATUS_OK = 0,
    ENGINE_STATUS_INVALID_ARGUMENT = 1,
    ENGINE_STATUS_FAILURE = 2
} EngineStatus;

/* Returns the semantic version of the public engine contract. */
const char *ENGINE_CALL engine_version(void);

/* Returns the ABI generation used to detect incompatible integrations. */
unsigned int ENGINE_CALL engine_abi_version(void);

/* Returns a static, human-readable label for every EngineStatus value. */
const char *ENGINE_CALL engine_status_string(EngineStatus status);

#endif /* ENGINE_CORE_H */
