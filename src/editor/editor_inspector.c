/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor.h"

#include <float.h>
#include <string.h>

typedef struct EditorComponentCommand {
    Ecs *ecs;
    Entity entity;
    uint32_t component_id;
    int adding;
    unsigned char *previous;
    unsigned char *next;
    size_t size;
} EditorComponentCommand;

typedef struct EditorEntityPoolState {
    EcsComponentPool *pool;
    uint32_t dense_index;
    unsigned char *component;
} EditorEntityPoolState;

typedef struct EditorEntityCommand {
    EditorState *editor;
    Ecs *ecs;
    Entity entity;
    uint32_t generation;
    uint32_t next_entity_index;
    uint32_t free_count;
    uint32_t pool_count;
    EditorEntityPoolState *pools;
    EditorSelection selection;
    int restore_selection;
} EditorEntityCommand;

static EcsComponentPool *editor_pool(Ecs *ecs, uint32_t component_id)
{
    uint32_t index;
    if (ecs == NULL) return NULL;
    for (index = 0u; index < ecs->pool_count; ++index) {
        if (ecs->pools[index].component_id == component_id) return &ecs->pools[index];
    }
    return NULL;
}

EngineStatus ENGINE_CALL editor_inspector_init(EditorInspector *inspector,
                                              Arena *arena,
                                              Ecs *ecs,
                                              uint32_t component_capacity)
{
    if (inspector == NULL || arena == NULL || ecs == NULL || component_capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(inspector, 0, sizeof(*inspector));
    inspector->bindings = (EditorComponentBinding *)arena_alloc(
        arena, (size_t)component_capacity * sizeof(*inspector->bindings),
        _Alignof(EditorComponentBinding));
    if (inspector->bindings == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    inspector->ecs = ecs;
    inspector->capacity = component_capacity;
    return ENGINE_STATUS_OK;
}

const EditorComponentBinding *ENGINE_CALL editor_inspector_binding(
    const EditorInspector *inspector, uint32_t component_id)
{
    uint32_t index;
    if (inspector == NULL) return NULL;
    for (index = 0u; index < inspector->count; ++index) {
        if (inspector->bindings[index].component_id == component_id) {
            return &inspector->bindings[index];
        }
    }
    return NULL;
}

EngineStatus ENGINE_CALL editor_inspector_register(EditorInspector *inspector,
                                                  uint32_t component_id,
                                                  const StructDescriptor *descriptor,
                                                  const void *defaults)
{
    EcsComponentPool *pool;
    EditorComponentBinding *binding;
    size_t index;
    if (inspector == NULL || descriptor == NULL || descriptor->struct_name == NULL ||
        descriptor->fields == NULL || descriptor->field_count == 0u || defaults == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (inspector->count >= inspector->capacity) return ENGINE_STATUS_OUT_OF_MEMORY;
    if (editor_inspector_binding(inspector, component_id) != NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    pool = editor_pool(inspector->ecs, component_id);
    if (pool == NULL || pool->component_size != descriptor->total_size) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    for (index = 0u; index < descriptor->field_count; ++index) {
        const FieldDescriptor *field = &descriptor->fields[index];
        if (field->name == NULL || field->name[0] == '\0' ||
            field->offset > descriptor->total_size ||
            field->size > descriptor->total_size - field->offset) {
            return ENGINE_STATUS_INVALID_ARGUMENT;
        }
    }
    binding = &inspector->bindings[inspector->count++];
    binding->component_id = component_id;
    binding->descriptor = descriptor;
    binding->defaults = defaults;
    return ENGINE_STATUS_OK;
}

static EngineStatus ENGINE_CALL editor_component_execute(void *user_data)
{
    EditorComponentCommand *command = (EditorComponentCommand *)user_data;
    if (command->adding) {
        return ecs_add_component(command->ecs, command->entity, command->component_id,
                                 command->next);
    }
    return ecs_remove_component(command->ecs, command->entity, command->component_id);
}

static EngineStatus ENGINE_CALL editor_component_undo(void *user_data)
{
    EditorComponentCommand *command = (EditorComponentCommand *)user_data;
    if (command->adding) {
        return ecs_remove_component(command->ecs, command->entity, command->component_id);
    }
    return ecs_add_component(command->ecs, command->entity, command->component_id,
                             command->previous);
}

static EngineStatus editor_component_command(EditorState *editor,
                                             const EditorInspector *inspector,
                                             Entity entity,
                                             uint32_t component_id,
                                             int adding)
{
    const EditorComponentBinding *binding = editor_inspector_binding(inspector, component_id);
    EditorComponentCommand *payload;
    EditorCommand command;
    const void *current;
    if (editor == NULL || binding == NULL || !ecs_entity_alive(inspector->ecs, entity)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    current = ecs_get_component(inspector->ecs, entity, component_id);
    if ((adding && current != NULL) || (!adding && current == NULL)) {
        return ENGINE_STATUS_INVALID_STATE;
    }
    payload = (EditorComponentCommand *)arena_alloc(editor->commands.arena, sizeof(*payload),
                                                    _Alignof(EditorComponentCommand));
    if (payload == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memset(payload, 0, sizeof(*payload));
    payload->ecs = inspector->ecs;
    payload->entity = entity;
    payload->component_id = component_id;
    payload->adding = adding;
    payload->size = binding->descriptor->total_size;
    if (adding) {
        payload->next = (unsigned char *)arena_alloc(editor->commands.arena, payload->size,
                                                     _Alignof(long double));
        if (payload->next == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
        memcpy(payload->next, binding->defaults, payload->size);
    } else {
        payload->previous = (unsigned char *)arena_alloc(editor->commands.arena, payload->size,
                                                         _Alignof(long double));
        if (payload->previous == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
        memcpy(payload->previous, current, payload->size);
    }
    command.execute = editor_component_execute;
    command.undo = editor_component_undo;
    command.user_data = payload;
    return editor_command_execute(&editor->commands, &command);
}

EngineStatus ENGINE_CALL editor_inspector_add_component(EditorState *editor,
                                                       const EditorInspector *inspector,
                                                       Entity entity,
                                                       uint32_t component_id)
{
    return editor_component_command(editor, inspector, entity, component_id, 1);
}

EngineStatus ENGINE_CALL editor_inspector_remove_component(EditorState *editor,
                                                          const EditorInspector *inspector,
                                                          Entity entity,
                                                          uint32_t component_id)
{
    return editor_component_command(editor, inspector, entity, component_id, 0);
}

static int editor_number_valid(double value, const FieldDescriptor *field)
{
    return value == value && field->min_val <= field->max_val &&
           value >= field->min_val && value <= field->max_val;
}

static EngineStatus editor_write_field(const FieldDescriptor *field,
                                       unsigned char *target,
                                       const EditorFieldValue *value)
{
    void *data = target + field->offset;
    switch (field->type) {
    case FIELD_TYPE_INT:
        if (field->size != sizeof(int32_t) ||
            !editor_number_valid(value->integer, field)) return ENGINE_STATUS_VALIDATION_ERROR;
        memcpy(data, &value->integer, sizeof(value->integer));
        return ENGINE_STATUS_OK;
    case FIELD_TYPE_ENUM:
        if (field->size != sizeof(int32_t) || value->integer < 0 ||
            (size_t)value->integer >= field->enum_count ||
            !editor_number_valid(value->integer, field)) return ENGINE_STATUS_VALIDATION_ERROR;
        memcpy(data, &value->integer, sizeof(value->integer));
        return ENGINE_STATUS_OK;
    case FIELD_TYPE_FLOAT:
        if (field->size != sizeof(float) || value->floating < -FLT_MAX ||
            value->floating > FLT_MAX || !editor_number_valid(value->floating, field)) {
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        memcpy(data, &value->floating, sizeof(value->floating));
        return ENGINE_STATUS_OK;
    case FIELD_TYPE_BOOL:
        if (field->size != sizeof(bool)) return ENGINE_STATUS_VALIDATION_ERROR;
        memcpy(data, &value->boolean, sizeof(value->boolean));
        return ENGINE_STATUS_OK;
    case FIELD_TYPE_STRING:
        if (value->string == NULL || field->size == 0u ||
            strlen(value->string) >= field->size) return ENGINE_STATUS_VALIDATION_ERROR;
        memcpy(data, value->string, strlen(value->string) + 1u);
        return ENGINE_STATUS_OK;
    case FIELD_TYPE_VEC2:
        if (field->size != sizeof(Vector2) ||
            !editor_number_valid(value->vector.x, field) ||
            !editor_number_valid(value->vector.y, field) ||
            value->vector.x < -FLT_MAX || value->vector.x > FLT_MAX ||
            value->vector.y < -FLT_MAX || value->vector.y > FLT_MAX) {
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        memcpy(data, &value->vector, sizeof(value->vector));
        return ENGINE_STATUS_OK;
    case FIELD_TYPE_COLOR:
        if (field->size != sizeof(Color)) return ENGINE_STATUS_VALIDATION_ERROR;
        memcpy(data, &value->color, sizeof(value->color));
        return ENGINE_STATUS_OK;
    default:
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
}

static EngineStatus ENGINE_CALL editor_field_execute(void *user_data)
{
    EditorComponentCommand *command = (EditorComponentCommand *)user_data;
    void *component = ecs_get_component(command->ecs, command->entity, command->component_id);
    if (component == NULL) return ENGINE_STATUS_INVALID_STATE;
    memcpy(component, command->next, command->size);
    return ENGINE_STATUS_OK;
}

static EngineStatus ENGINE_CALL editor_field_undo(void *user_data)
{
    EditorComponentCommand *command = (EditorComponentCommand *)user_data;
    void *component = ecs_get_component(command->ecs, command->entity, command->component_id);
    if (component == NULL) return ENGINE_STATUS_INVALID_STATE;
    memcpy(component, command->previous, command->size);
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_inspector_edit_field(EditorState *editor,
                                                    const EditorInspector *inspector,
                                                    Entity entity,
                                                    uint32_t component_id,
                                                    size_t field_index,
                                                    const EditorFieldValue *value)
{
    const EditorComponentBinding *binding = editor_inspector_binding(inspector, component_id);
    const FieldDescriptor *field;
    const void *current;
    EditorComponentCommand *payload;
    EditorCommand command;
    EngineStatus status;
    if (editor == NULL || binding == NULL || value == NULL ||
        field_index >= binding->descriptor->field_count) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    current = ecs_get_component(inspector->ecs, entity, component_id);
    if (current == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    field = &binding->descriptor->fields[field_index];
    payload = (EditorComponentCommand *)arena_alloc(editor->commands.arena, sizeof(*payload),
                                                    _Alignof(EditorComponentCommand));
    if (payload == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memset(payload, 0, sizeof(*payload));
    payload->ecs = inspector->ecs;
    payload->entity = entity;
    payload->component_id = component_id;
    payload->size = binding->descriptor->total_size;
    payload->previous = (unsigned char *)arena_alloc(editor->commands.arena, payload->size,
                                                     _Alignof(long double));
    payload->next = (unsigned char *)arena_alloc(editor->commands.arena, payload->size,
                                                 _Alignof(long double));
    if (payload->previous == NULL || payload->next == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memcpy(payload->previous, current, payload->size);
    memcpy(payload->next, current, payload->size);
    status = editor_write_field(field, payload->next, value);
    if (status != ENGINE_STATUS_OK) return status;
    if (memcmp(payload->previous, payload->next, payload->size) == 0) return ENGINE_STATUS_OK;
    command.execute = editor_field_execute;
    command.undo = editor_field_undo;
    command.user_data = payload;
    return editor_command_execute(&editor->commands, &command);
}

static EngineStatus ENGINE_CALL editor_entity_execute(void *user_data)
{
    EditorEntityCommand *command = (EditorEntityCommand *)user_data;
    EngineStatus status = ecs_destroy_entity(command->ecs, command->entity);
    if (status == ENGINE_STATUS_OK && command->restore_selection) {
        editor_clear_selection(command->editor);
    }
    return status;
}

static EngineStatus ENGINE_CALL editor_entity_undo(void *user_data)
{
    EditorEntityCommand *command = (EditorEntityCommand *)user_data;
    uint32_t entity_index = ecs_entity_index(command->entity);
    uint32_t index;
    if (ecs_entity_alive(command->ecs, command->entity)) return ENGINE_STATUS_INVALID_STATE;
    for (index = 0u; index < command->pool_count; ++index) {
        EditorEntityPoolState *state = &command->pools[index];
        EcsComponentPool *pool = state->pool;
        uint32_t target;
        for (target = pool->dense_count; target > state->dense_index; --target) {
            Entity moved = pool->dense_entities[target - 1u];
            pool->dense_entities[target] = moved;
            memcpy(pool->dense_components + (size_t)target * pool->component_size,
                   pool->dense_components + (size_t)(target - 1u) * pool->component_size,
                   pool->component_size);
            pool->sparse[ecs_entity_index(moved)] = target + 1u;
        }
        pool->dense_entities[state->dense_index] = command->entity;
        memcpy(pool->dense_components + (size_t)state->dense_index * pool->component_size,
               state->component, pool->component_size);
        pool->sparse[entity_index] = state->dense_index + 1u;
        pool->dense_count += 1u;
    }
    command->ecs->generations[entity_index] = command->generation;
    command->ecs->next_entity_index = command->next_entity_index;
    command->ecs->free_count = command->free_count;
    if (command->restore_selection) command->editor->selection = command->selection;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_inspector_delete_entity(EditorState *editor,
                                                       EditorInspector *inspector,
                                                       Entity entity)
{
    EditorEntityCommand *payload;
    EditorCommand command;
    uint32_t entity_index;
    uint32_t pool_index;
    if (editor == NULL || inspector == NULL || !ecs_entity_alive(inspector->ecs, entity)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    payload = (EditorEntityCommand *)arena_alloc(editor->commands.arena, sizeof(*payload),
                                                 _Alignof(EditorEntityCommand));
    if (payload == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memset(payload, 0, sizeof(*payload));
    payload->editor = editor;
    payload->ecs = inspector->ecs;
    payload->entity = entity;
    entity_index = ecs_entity_index(entity);
    payload->generation = inspector->ecs->generations[entity_index];
    payload->next_entity_index = inspector->ecs->next_entity_index;
    payload->free_count = inspector->ecs->free_count;
    payload->pools = (EditorEntityPoolState *)arena_alloc(
        editor->commands.arena, (size_t)inspector->ecs->pool_count * sizeof(*payload->pools),
        _Alignof(EditorEntityPoolState));
    if (payload->pools == NULL && inspector->ecs->pool_count > 0u) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    for (pool_index = 0u; pool_index < inspector->ecs->pool_count; ++pool_index) {
        EcsComponentPool *pool = &inspector->ecs->pools[pool_index];
        if (pool->sparse[entity_index] != 0u) {
            EditorEntityPoolState *state = &payload->pools[payload->pool_count++];
            state->pool = pool;
            state->dense_index = pool->sparse[entity_index] - 1u;
            state->component = (unsigned char *)arena_alloc(editor->commands.arena,
                                                            pool->component_size,
                                                            _Alignof(long double));
            if (state->component == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
            memcpy(state->component,
                   pool->dense_components + (size_t)state->dense_index * pool->component_size,
                   pool->component_size);
        }
    }
    payload->restore_selection = editor->selection.type == EDITOR_SELECTION_ENTITY &&
                                 editor->selection.entity == entity;
    payload->selection = editor->selection;
    command.execute = editor_entity_execute;
    command.undo = editor_entity_undo;
    command.user_data = payload;
    return editor_command_execute(&editor->commands, &command);
}
