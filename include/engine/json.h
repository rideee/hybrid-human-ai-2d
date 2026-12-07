/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_JSON_H
#define ENGINE_JSON_H

#include "engine/reflection.h"
#include "engine/types.h"

#include <stddef.h>

/* Writes an unformatted JSON object with recursively alphabetized keys. */
EngineStatus ENGINE_CALL json_write_struct(const StructDescriptor *descriptor,
                                           const void *instance,
                                           char *output,
                                           size_t output_capacity);

/* Requires every declared field, rejects unknown fields and validates ranges. */
EngineStatus ENGINE_CALL json_read_struct(const StructDescriptor *descriptor,
                                          const char *json,
                                          size_t json_length,
                                          void *instance);

#endif /* ENGINE_JSON_H */
