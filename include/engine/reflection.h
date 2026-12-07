/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_REFLECTION_H
#define ENGINE_REFLECTION_H

#include <stddef.h>
#include <stdint.h>

typedef enum FieldType {
    FIELD_TYPE_INT = 0,
    FIELD_TYPE_FLOAT = 1,
    FIELD_TYPE_BOOL = 2,
    FIELD_TYPE_STRING = 3,
    FIELD_TYPE_VEC2 = 4,
    FIELD_TYPE_COLOR = 5,
    FIELD_TYPE_ENUM = 6
} FieldType;

typedef struct Vector2 {
    float x;
    float y;
} Vector2;

typedef struct Color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} Color;

typedef struct FieldDescriptor {
    const char *name;
    FieldType type;
    size_t offset;
    size_t size;
    double min_val;
    double max_val;
    const char *const *enum_names;
    size_t enum_count;
} FieldDescriptor;

typedef struct StructDescriptor {
    const char *struct_name;
    size_t total_size;
    size_t field_count;
    const FieldDescriptor *fields;
} StructDescriptor;

#define ENGINE_ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

#endif /* ENGINE_REFLECTION_H */
