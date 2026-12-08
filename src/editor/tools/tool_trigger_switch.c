/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor_tool.h"

#include "cJSON.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef struct TriggerSwitchAddCommand {
    TriggerSwitchGraph *graph;
    TriggerSwitchRelation relation;
    uint32_t previous_next_id;
} TriggerSwitchAddCommand;

typedef struct TriggerSwitchRemoveCommand {
    TriggerSwitchGraph *graph;
    TriggerSwitchRelation relation;
    uint32_t index;
} TriggerSwitchRemoveCommand;

static int trigger_switch_relation_valid(const TriggerSwitchRelation *relation)
{
    return relation != NULL && relation->source != ECS_INVALID_ENTITY &&
           relation->gate != ECS_INVALID_ENTITY && relation->source != relation->gate &&
           relation->flag_index < 256u &&
           (relation->kind == TRIGGER_SWITCH_LEVER ||
            relation->kind == TRIGGER_SWITCH_PRESSURE_PLATE) &&
           (relation->inverted == 0 || relation->inverted == 1);
}

EngineStatus ENGINE_CALL trigger_switch_init(TriggerSwitchGraph *graph,
                                            Arena *arena,
                                            uint32_t capacity)
{
    if (graph == NULL || arena == NULL || capacity == 0u) return ENGINE_STATUS_INVALID_ARGUMENT;
    memset(graph, 0, sizeof(*graph));
    graph->relations = (TriggerSwitchRelation *)arena_alloc(
        arena, (size_t)capacity * sizeof(*graph->relations), _Alignof(TriggerSwitchRelation));
    if (graph->relations == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    graph->arena = arena;
    graph->capacity = capacity;
    graph->next_id = 1u;
    return ENGINE_STATUS_OK;
}

static EngineStatus ENGINE_CALL trigger_switch_add_execute(void *user_data)
{
    TriggerSwitchAddCommand *command = (TriggerSwitchAddCommand *)user_data;
    if (command->graph->count >= command->graph->capacity) return ENGINE_STATUS_OUT_OF_MEMORY;
    command->graph->relations[command->graph->count++] = command->relation;
    command->graph->next_id = command->relation.id + 1u;
    return ENGINE_STATUS_OK;
}

static EngineStatus ENGINE_CALL trigger_switch_add_undo(void *user_data)
{
    TriggerSwitchAddCommand *command = (TriggerSwitchAddCommand *)user_data;
    if (command->graph->count == 0u) return ENGINE_STATUS_INVALID_STATE;
    command->graph->count -= 1u;
    command->graph->next_id = command->previous_next_id;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL trigger_switch_add(EditorState *editor,
                                           TriggerSwitchGraph *graph,
                                           const TriggerSwitchRelation *relation,
                                           uint32_t *relation_id)
{
    TriggerSwitchAddCommand *payload;
    EditorCommand command;
    uint32_t index;
    if (relation_id != NULL) *relation_id = 0u;
    if (editor == NULL || graph == NULL || !trigger_switch_relation_valid(relation)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    if (graph->count >= graph->capacity || graph->next_id == 0u) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    for (index = 0u; index < graph->count; ++index) {
        const TriggerSwitchRelation *current = &graph->relations[index];
        if (current->source == relation->source && current->gate == relation->gate &&
            current->flag_index == relation->flag_index) {
            return ENGINE_STATUS_INVALID_STATE;
        }
    }
    payload = (TriggerSwitchAddCommand *)arena_alloc(editor->commands.arena, sizeof(*payload),
                                                     _Alignof(TriggerSwitchAddCommand));
    if (payload == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    payload->graph = graph;
    payload->relation = *relation;
    payload->relation.id = graph->next_id;
    payload->previous_next_id = graph->next_id;
    command.execute = trigger_switch_add_execute;
    command.undo = trigger_switch_add_undo;
    command.user_data = payload;
    {
        EngineStatus status = editor_command_execute(&editor->commands, &command);
        if (status == ENGINE_STATUS_OK && relation_id != NULL) *relation_id = payload->relation.id;
        return status;
    }
}

static EngineStatus ENGINE_CALL trigger_switch_remove_execute(void *user_data)
{
    TriggerSwitchRemoveCommand *command = (TriggerSwitchRemoveCommand *)user_data;
    uint32_t last;
    if (command->index >= command->graph->count) return ENGINE_STATUS_INVALID_STATE;
    last = command->graph->count - 1u;
    command->graph->relations[command->index] = command->graph->relations[last];
    command->graph->count = last;
    return ENGINE_STATUS_OK;
}

static EngineStatus ENGINE_CALL trigger_switch_remove_undo(void *user_data)
{
    TriggerSwitchRemoveCommand *command = (TriggerSwitchRemoveCommand *)user_data;
    TriggerSwitchRelation moved;
    if (command->graph->count >= command->graph->capacity) return ENGINE_STATUS_OUT_OF_MEMORY;
    if (command->index < command->graph->count) {
        moved = command->graph->relations[command->index];
        command->graph->relations[command->graph->count] = moved;
    }
    command->graph->relations[command->index] = command->relation;
    command->graph->count += 1u;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL trigger_switch_remove(EditorState *editor,
                                              TriggerSwitchGraph *graph,
                                              uint32_t relation_id)
{
    TriggerSwitchRemoveCommand *payload;
    EditorCommand command;
    uint32_t index;
    if (editor == NULL || graph == NULL || relation_id == 0u) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    for (index = 0u; index < graph->count; ++index) {
        if (graph->relations[index].id == relation_id) break;
    }
    if (index == graph->count) return ENGINE_STATUS_INVALID_ARGUMENT;
    payload = (TriggerSwitchRemoveCommand *)arena_alloc(editor->commands.arena, sizeof(*payload),
                                                        _Alignof(TriggerSwitchRemoveCommand));
    if (payload == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    payload->graph = graph;
    payload->relation = graph->relations[index];
    payload->index = index;
    command.execute = trigger_switch_remove_execute;
    command.undo = trigger_switch_remove_undo;
    command.user_data = payload;
    return editor_command_execute(&editor->commands, &command);
}

EngineStatus ENGINE_CALL trigger_switch_validate(const TriggerSwitchGraph *graph,
                                                const Ecs *ecs)
{
    uint32_t index;
    if (graph == NULL || graph->count > graph->capacity ||
        (graph->count > 0u && graph->relations == NULL)) return ENGINE_STATUS_INVALID_ARGUMENT;
    for (index = 0u; index < graph->count; ++index) {
        const TriggerSwitchRelation *relation = &graph->relations[index];
        uint32_t previous;
        if (relation->id == 0u || !trigger_switch_relation_valid(relation)) {
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        if (ecs != NULL && (!ecs_entity_alive(ecs, relation->source) ||
                            !ecs_entity_alive(ecs, relation->gate))) {
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        for (previous = 0u; previous < index; ++previous) {
            if (graph->relations[previous].id == relation->id) {
                return ENGINE_STATUS_VALIDATION_ERROR;
            }
        }
    }
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL trigger_switch_update(TriggerSwitchGraph *graph,
                                              EventQueue *events,
                                              WorldFlags *flags)
{
    const EngineEvent *event;
    uint32_t remaining;
    if (graph == NULL || events == NULL || flags == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    remaining = event_pending_count(events);
    while (remaining > 0u) {
        event = event_consume(events);
        if (event == NULL) return ENGINE_STATUS_INVALID_STATE;
        remaining -= 1u;
        uint32_t index;
        for (index = 0u; index < graph->count; ++index) {
            const TriggerSwitchRelation *relation = &graph->relations[index];
            int value;
            if (event->source != relation->source) continue;
            if (relation->kind == TRIGGER_SWITCH_PRESSURE_PLATE) {
                if (event->type != ENGINE_EVENT_TRIGGER) continue;
                value = event->value != 0;
            } else {
                if (event->type != ENGINE_EVENT_INTERACTION &&
                    event->type != ENGINE_EVENT_SWITCH) continue;
                value = !world_flags_get(flags, relation->flag_index);
            }
            if (relation->inverted != 0) value = !value;
            {
                EngineStatus status = world_flags_set(flags, relation->flag_index, value);
                if (status != ENGINE_STATUS_OK) return status;
                status = event_publish(events, ENGINE_EVENT_SWITCH, event->tick, relation->source,
                                       relation->gate, value, 0u);
                if (status != ENGINE_STATUS_OK) return status;
            }
        }
    }
    return ENGINE_STATUS_OK;
}

static cJSON *trigger_switch_to_json(const TriggerSwitchGraph *graph)
{
    cJSON *root = cJSON_CreateObject();
    cJSON *relations = cJSON_CreateArray();
    uint32_t index;
    if (root == NULL || relations == NULL) {
        cJSON_Delete(root);
        cJSON_Delete(relations);
        return NULL;
    }
    cJSON_AddItemToObject(root, "relations", relations);
    if (cJSON_AddNumberToObject(root, "schema_version", 1.0) == NULL) {
        cJSON_Delete(root);
        return NULL;
    }
    for (index = 0u; index < graph->count; ++index) {
        const TriggerSwitchRelation *relation = &graph->relations[index];
        cJSON *object = cJSON_CreateObject();
        if (object == NULL ||
            cJSON_AddNumberToObject(object, "flag_index", relation->flag_index) == NULL ||
            cJSON_AddNumberToObject(object, "gate", relation->gate) == NULL ||
            cJSON_AddNumberToObject(object, "id", relation->id) == NULL ||
            cJSON_AddNumberToObject(object, "inverted", relation->inverted) == NULL ||
            cJSON_AddNumberToObject(object, "kind", relation->kind) == NULL ||
            cJSON_AddNumberToObject(object, "source", relation->source) == NULL) {
            cJSON_Delete(object);
            cJSON_Delete(root);
            return NULL;
        }
        cJSON_AddItemToArray(relations, object);
    }
    return root;
}

EngineStatus ENGINE_CALL trigger_switch_write_json(const TriggerSwitchGraph *graph,
                                                  char *output,
                                                  size_t output_capacity)
{
    cJSON *root;
    char *printed;
    size_t length;
    if (graph == NULL || output == NULL || output_capacity == 0u ||
        trigger_switch_validate(graph, NULL) != ENGINE_STATUS_OK) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    root = trigger_switch_to_json(graph);
    if (root == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    printed = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (printed == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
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

static int trigger_switch_json_uint(const cJSON *object, const char *name, uint32_t *value)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);
    if (!cJSON_IsNumber(item) || item->valuedouble < 0.0 ||
        item->valuedouble > UINT32_MAX ||
        item->valuedouble != (double)(uint32_t)item->valuedouble) return 0;
    *value = (uint32_t)item->valuedouble;
    return 1;
}

EngineStatus ENGINE_CALL trigger_switch_load_json(TriggerSwitchGraph *graph,
                                                 Arena *arena,
                                                 const char *json,
                                                 size_t length,
                                                 const Ecs *ecs)
{
    cJSON *root;
    const cJSON *relations;
    uint32_t schema_version;
    uint32_t capacity;
    uint32_t index;
    EngineStatus status;
    if (graph == NULL || arena == NULL || json == NULL || length == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    root = cJSON_ParseWithLength(json, length);
    if (!cJSON_IsObject(root) || !trigger_switch_json_uint(root, "schema_version", &schema_version) ||
        schema_version != 1u) {
        cJSON_Delete(root);
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    relations = cJSON_GetObjectItemCaseSensitive(root, "relations");
    if (!cJSON_IsArray(relations) || cJSON_GetArraySize(relations) < 0) {
        cJSON_Delete(root);
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    capacity = (uint32_t)cJSON_GetArraySize(relations);
    status = trigger_switch_init(graph, arena, capacity == 0u ? 1u : capacity);
    if (status != ENGINE_STATUS_OK) {
        cJSON_Delete(root);
        return status;
    }
    for (index = 0u; index < capacity; ++index) {
        const cJSON *object = cJSON_GetArrayItem(relations, (int)index);
        TriggerSwitchRelation relation;
        memset(&relation, 0, sizeof(relation));
        if (!cJSON_IsObject(object) || !trigger_switch_json_uint(object, "id", &relation.id) ||
            !trigger_switch_json_uint(object, "source", &relation.source) ||
            !trigger_switch_json_uint(object, "gate", &relation.gate) ||
            !trigger_switch_json_uint(object, "flag_index", &relation.flag_index)) {
            cJSON_Delete(root);
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        {
            uint32_t kind;
            uint32_t inverted;
            if (!trigger_switch_json_uint(object, "kind", &kind) || kind > INT32_MAX ||
                !trigger_switch_json_uint(object, "inverted", &inverted) || inverted > INT32_MAX) {
                cJSON_Delete(root);
                return ENGINE_STATUS_VALIDATION_ERROR;
            }
            relation.kind = (int32_t)kind;
            relation.inverted = (int32_t)inverted;
        }
        if (!trigger_switch_relation_valid(&relation)) {
            cJSON_Delete(root);
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        graph->relations[graph->count++] = relation;
        if (relation.id >= graph->next_id) graph->next_id = relation.id + 1u;
    }
    cJSON_Delete(root);
    return trigger_switch_validate(graph, ecs);
}

static EngineStatus trigger_switch_replace_file(const char *temporary, const char *path)
{
#ifdef _WIN32
    return MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)
               ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
#else
    return rename(temporary, path) == 0 ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
#endif
}

EngineStatus ENGINE_CALL trigger_switch_save(const TriggerSwitchGraph *graph,
                                            const char *path)
{
    cJSON *root;
    char *printed;
    char temporary[1024];
    size_t path_length;
    size_t length;
    FILE *file;
    EngineStatus result = ENGINE_STATUS_OK;
    if (graph == NULL || path == NULL || path[0] == '\0' ||
        trigger_switch_validate(graph, NULL) != ENGINE_STATUS_OK) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    path_length = strlen(path);
    if (path_length + 5u > sizeof(temporary)) return ENGINE_STATUS_INVALID_ARGUMENT;
    root = trigger_switch_to_json(graph);
    if (root == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    printed = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (printed == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memcpy(temporary, path, path_length);
    memcpy(temporary + path_length, ".tmp", 5u);
    length = strlen(printed);
    file = fopen(temporary, "wb");
    if (file == NULL) {
        cJSON_free(printed);
        return ENGINE_STATUS_FAILURE;
    }
    if (fwrite(printed, 1u, length, file) != length || fflush(file) != 0) {
        result = ENGINE_STATUS_FAILURE;
    }
    cJSON_free(printed);
    if (fclose(file) != 0) result = ENGINE_STATUS_FAILURE;
    if (result == ENGINE_STATUS_OK) result = trigger_switch_replace_file(temporary, path);
    if (result != ENGINE_STATUS_OK) remove(temporary);
    return result;
}

static EngineStatus ENGINE_CALL trigger_switch_tool_init(EditorToolContext *context,
                                                         void *user_data)
{
    TriggerSwitchTool *tool = (TriggerSwitchTool *)user_data;
    if (context == NULL || tool == NULL || tool->graph == NULL || tool->ecs == NULL ||
        context->editor == NULL || context->ecs != tool->ecs) return ENGINE_STATUS_INVALID_ARGUMENT;
    tool->selected_source = ECS_INVALID_ENTITY;
    tool->selected_gate = ECS_INVALID_ENTITY;
    tool->flag_index = 0u;
    tool->kind = TRIGGER_SWITCH_LEVER;
    tool->inverted = 0;
    return ENGINE_STATUS_OK;
}

static void ENGINE_CALL trigger_switch_tool_gui(EditorToolContext *context, void *user_data)
{
    TriggerSwitchTool *tool = (TriggerSwitchTool *)user_data;
    Entity selected;
    if (context == NULL || tool == NULL) return;
    tool->gui_calls += 1u;
    if (context->editor->selection.type != EDITOR_SELECTION_ENTITY) return;
    selected = context->editor->selection.entity;
    if (!ecs_entity_alive(tool->ecs, selected)) return;
    if (tool->selected_source == ECS_INVALID_ENTITY || tool->selected_gate != ECS_INVALID_ENTITY) {
        tool->selected_source = selected;
        tool->selected_gate = ECS_INVALID_ENTITY;
    } else if (selected != tool->selected_source) {
        tool->selected_gate = selected;
    }
}

static void ENGINE_CALL trigger_switch_tool_shutdown(EditorToolContext *context, void *user_data)
{
    TriggerSwitchTool *tool = (TriggerSwitchTool *)user_data;
    (void)context;
    if (tool == NULL) return;
    tool->selected_source = ECS_INVALID_ENTITY;
    tool->selected_gate = ECS_INVALID_ENTITY;
    tool->shutdown_calls += 1u;
}

void ENGINE_CALL editor_tool_trigger_switch(EditorTool *tool,
                                           TriggerSwitchTool *user_data)
{
    if (tool == NULL) return;
    memset(tool, 0, sizeof(*tool));
    tool->name = "trigger_switch";
    tool->on_init = trigger_switch_tool_init;
    tool->on_gui = trigger_switch_tool_gui;
    tool->on_shutdown = trigger_switch_tool_shutdown;
    tool->user_data = user_data;
}
