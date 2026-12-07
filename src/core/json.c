/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/json.h"

#include "cJSON.h"

#include <float.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int descriptor_valid(const StructDescriptor *descriptor)
{
    size_t index;

    if (descriptor == NULL || descriptor->struct_name == NULL ||
        descriptor->fields == NULL || descriptor->field_count == 0u) {
        return 0;
    }
    for (index = 0u; index < descriptor->field_count; ++index) {
        if (descriptor->fields[index].name == NULL ||
            descriptor->fields[index].name[0] == '\0' ||
            descriptor->fields[index].offset > descriptor->total_size ||
            descriptor->fields[index].size >
                descriptor->total_size - descriptor->fields[index].offset) {
            return 0;
        }
    }
    return 1;
}

static const FieldDescriptor *find_field(const StructDescriptor *descriptor,
                                         const char *name)
{
    size_t index;

    for (index = 0u; index < descriptor->field_count; ++index) {
        if (strcmp(descriptor->fields[index].name, name) == 0) {
            return &descriptor->fields[index];
        }
    }
    return NULL;
}

static int add_field(cJSON *root,
                     const FieldDescriptor *field,
                     const unsigned char *base)
{
    const void *data = base + field->offset;
    cJSON *nested;
    const Vector2 *vector;
    const Color *color;

    switch (field->type) {
    case FIELD_TYPE_INT:
    case FIELD_TYPE_ENUM:
        return cJSON_AddNumberToObject(root, field->name,
                                       (double)(*(const int32_t *)data)) != NULL;
    case FIELD_TYPE_FLOAT:
        return cJSON_AddNumberToObject(root, field->name,
                                       (double)(*(const float *)data)) != NULL;
    case FIELD_TYPE_BOOL:
        return cJSON_AddBoolToObject(root, field->name,
                                     *(const bool *)data) != NULL;
    case FIELD_TYPE_STRING:
        return cJSON_AddStringToObject(root, field->name,
                                       (const char *)data) != NULL;
    case FIELD_TYPE_VEC2:
        vector = (const Vector2 *)data;
        nested = cJSON_CreateObject();
        if (nested == NULL ||
            cJSON_AddNumberToObject(nested, "x", vector->x) == NULL ||
            cJSON_AddNumberToObject(nested, "y", vector->y) == NULL) {
            cJSON_Delete(nested);
            return 0;
        }
        cJSON_AddItemToObject(root, field->name, nested);
        return 1;
    case FIELD_TYPE_COLOR:
        color = (const Color *)data;
        nested = cJSON_CreateObject();
        if (nested == NULL ||
            cJSON_AddNumberToObject(nested, "a", color->a) == NULL ||
            cJSON_AddNumberToObject(nested, "b", color->b) == NULL ||
            cJSON_AddNumberToObject(nested, "g", color->g) == NULL ||
            cJSON_AddNumberToObject(nested, "r", color->r) == NULL) {
            cJSON_Delete(nested);
            return 0;
        }
        cJSON_AddItemToObject(root, field->name, nested);
        return 1;
    default:
        return 0;
    }
}

EngineStatus ENGINE_CALL json_write_struct(const StructDescriptor *descriptor,
                                           const void *instance,
                                           char *output,
                                           size_t output_capacity)
{
    cJSON *root;
    char *printed;
    const char *previous = NULL;
    size_t emitted;
    size_t length;

    if (!descriptor_valid(descriptor) || instance == NULL || output == NULL ||
        output_capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    root = cJSON_CreateObject();
    if (root == NULL) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }

    for (emitted = 0u; emitted < descriptor->field_count; ++emitted) {
        const FieldDescriptor *next = NULL;
        size_t index;
        for (index = 0u; index < descriptor->field_count; ++index) {
            const FieldDescriptor *candidate = &descriptor->fields[index];
            if ((previous == NULL || strcmp(candidate->name, previous) > 0) &&
                (next == NULL || strcmp(candidate->name, next->name) < 0)) {
                next = candidate;
            }
        }
        if (next == NULL || !add_field(root, next, (const unsigned char *)instance)) {
            cJSON_Delete(root);
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        previous = next->name;
    }

    printed = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (printed == NULL) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    length = strlen(printed);
    if (length + 1u > output_capacity) {
        cJSON_free(printed);
        output[0] = '\0';
        return ENGINE_STATUS_BUFFER_TOO_SMALL;
    }
    memcpy(output, printed, length + 1u);
    cJSON_free(printed);
    return ENGINE_STATUS_OK;
}

static int field_occurrences(const cJSON *root, const char *name)
{
    const cJSON *child;
    int count = 0;

    for (child = root->child; child != NULL; child = child->next) {
        if (child->string != NULL && strcmp(child->string, name) == 0) {
            count += 1;
        }
    }
    return count;
}

static int read_number(const cJSON *root,
                       const char *name,
                       double minimum,
                       double maximum,
                       double *output)
{
    const cJSON *value = cJSON_GetObjectItemCaseSensitive(root, name);
    if (!cJSON_IsNumber(value) || value->valuedouble < minimum ||
        value->valuedouble > maximum) {
        return 0;
    }
    *output = value->valuedouble;
    return 1;
}

static int read_int32(const cJSON *value,
                      double minimum,
                      double maximum,
                      int32_t *output)
{
    int32_t converted;

    if (!cJSON_IsNumber(value) || value->valuedouble < minimum ||
        value->valuedouble > maximum || value->valuedouble < INT32_MIN ||
        value->valuedouble > INT32_MAX) {
        return 0;
    }
    converted = (int32_t)value->valuedouble;
    if ((double)converted != value->valuedouble) {
        return 0;
    }
    *output = converted;
    return 1;
}

static int read_field(const FieldDescriptor *field,
                      const cJSON *value,
                      unsigned char *base)
{
    void *data = base + field->offset;
    const cJSON *child;
    double number;
    Vector2 *vector;
    Color *color;

    if (field->min_val > field->max_val) {
        return 0;
    }
    switch (field->type) {
    case FIELD_TYPE_INT:
    case FIELD_TYPE_ENUM:
        return field->size == sizeof(int32_t) &&
               read_int32(value, field->min_val, field->max_val, (int32_t *)data);
    case FIELD_TYPE_FLOAT:
        if (field->size != sizeof(float) || !cJSON_IsNumber(value) ||
            value->valuedouble < field->min_val ||
            value->valuedouble > field->max_val ||
            value->valuedouble < -FLT_MAX || value->valuedouble > FLT_MAX) {
            return 0;
        }
        *(float *)data = (float)value->valuedouble;
        return 1;
    case FIELD_TYPE_BOOL:
        if (field->size != sizeof(bool) || !cJSON_IsBool(value)) {
            return 0;
        }
        *(bool *)data = cJSON_IsTrue(value) != 0;
        return 1;
    case FIELD_TYPE_STRING:
        if (!cJSON_IsString(value) || value->valuestring == NULL ||
            strlen(value->valuestring) >= field->size) {
            return 0;
        }
        memcpy(data, value->valuestring, strlen(value->valuestring) + 1u);
        return 1;
    case FIELD_TYPE_VEC2:
        if (field->size != sizeof(Vector2) || !cJSON_IsObject(value)) {
            return 0;
        }
        for (child = value->child; child != NULL; child = child->next) {
            if (child->string == NULL ||
                (strcmp(child->string, "x") != 0 && strcmp(child->string, "y") != 0) ||
                field_occurrences(value, child->string) != 1) {
                return 0;
            }
        }
        vector = (Vector2 *)data;
        if (!read_number(value, "x", -FLT_MAX, FLT_MAX, &number)) {
            return 0;
        }
        vector->x = (float)number;
        if (!read_number(value, "y", -FLT_MAX, FLT_MAX, &number)) {
            return 0;
        }
        vector->y = (float)number;
        return 1;
    case FIELD_TYPE_COLOR:
        if (field->size != sizeof(Color) || !cJSON_IsObject(value)) {
            return 0;
        }
        color = (Color *)data;
        for (child = value->child; child != NULL; child = child->next) {
            int32_t channel;
            if (child->string == NULL || strlen(child->string) != 1u ||
                strchr("abgr", child->string[0]) == NULL ||
                field_occurrences(value, child->string) != 1 ||
                !read_int32(child, 0.0, 255.0, &channel)) {
                return 0;
            }
            switch (child->string[0]) {
            case 'a': color->a = (uint8_t)channel; break;
            case 'b': color->b = (uint8_t)channel; break;
            case 'g': color->g = (uint8_t)channel; break;
            case 'r': color->r = (uint8_t)channel; break;
            default: return 0;
            }
        }
        return field_occurrences(value, "a") == 1 &&
               field_occurrences(value, "b") == 1 &&
               field_occurrences(value, "g") == 1 &&
               field_occurrences(value, "r") == 1;
    default:
        return 0;
    }
}

EngineStatus ENGINE_CALL json_read_struct(const StructDescriptor *descriptor,
                                          const char *json,
                                          size_t json_length,
                                          void *instance)
{
    cJSON *root;
    const cJSON *child;
    size_t index;

    if (!descriptor_valid(descriptor) || json == NULL || json_length == 0u ||
        instance == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }

    root = cJSON_ParseWithLength(json, json_length);
    if (root == NULL || !cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return ENGINE_STATUS_VALIDATION_ERROR;
    }

    for (child = root->child; child != NULL; child = child->next) {
        if (child->string == NULL || find_field(descriptor, child->string) == NULL ||
            field_occurrences(root, child->string) != 1) {
            cJSON_Delete(root);
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
    }
    for (index = 0u; index < descriptor->field_count; ++index) {
        const FieldDescriptor *field = &descriptor->fields[index];
        const cJSON *value = cJSON_GetObjectItemCaseSensitive(root, field->name);
        if (value == NULL ||
            !read_field(field, value, (unsigned char *)instance)) {
            cJSON_Delete(root);
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
    }

    cJSON_Delete(root);
    return ENGINE_STATUS_OK;
}
