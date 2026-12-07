/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_TYPES_H
#define ENGINE_TYPES_H

#ifdef _MSC_VER
#define ENGINE_CALL __cdecl
#else
#define ENGINE_CALL
#endif

typedef enum EngineStatus {
    ENGINE_STATUS_OK = 0,
    ENGINE_STATUS_INVALID_ARGUMENT = 1,
    ENGINE_STATUS_FAILURE = 2,
    ENGINE_STATUS_OUT_OF_MEMORY = 3,
    ENGINE_STATUS_INVALID_STATE = 4
} EngineStatus;

#endif /* ENGINE_TYPES_H */
