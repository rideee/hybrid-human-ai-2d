/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor.h"

#include "engine/json.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define EDITOR_PROJECT_FIELDS 7u
#define EDITOR_JSON_CAPACITY 1024u

typedef struct EditorTileCommand {
    Tilemap *map;
    TileLayer layer;
    int32_t x;
    int32_t y;
    Tile previous;
    Tile next;
} EditorTileCommand;

static const FieldDescriptor EDITOR_PROJECT_FIELD_DESCRIPTORS[EDITOR_PROJECT_FIELDS] = {
    {"schema_version", FIELD_TYPE_INT, offsetof(EditorProjectData, schema_version),
     sizeof(int32_t), 1.0, 1.0, NULL, 0u},
    {"overlays", FIELD_TYPE_INT, offsetof(EditorProjectData, overlays), sizeof(int32_t),
     0.0, 31.0, NULL, 0u},
    {"selection_type", FIELD_TYPE_INT, offsetof(EditorProjectData, selection_type),
     sizeof(int32_t), 0.0, 2.0, NULL, 0u},
    {"entity", FIELD_TYPE_INT, offsetof(EditorProjectData, entity), sizeof(int32_t),
     0.0, (double)INT32_MAX, NULL, 0u},
    {"tile_x", FIELD_TYPE_INT, offsetof(EditorProjectData, tile_x), sizeof(int32_t),
     (double)INT32_MIN, (double)INT32_MAX, NULL, 0u},
    {"tile_y", FIELD_TYPE_INT, offsetof(EditorProjectData, tile_y), sizeof(int32_t),
     (double)INT32_MIN, (double)INT32_MAX, NULL, 0u},
    {"tile_layer", FIELD_TYPE_INT, offsetof(EditorProjectData, tile_layer), sizeof(int32_t),
     0.0, 4.0, NULL, 0u}
};

const StructDescriptor EDITOR_PROJECT_DESCRIPTOR = {
    "EditorProject", sizeof(EditorProjectData), EDITOR_PROJECT_FIELDS,
    EDITOR_PROJECT_FIELD_DESCRIPTORS
};

EngineStatus ENGINE_CALL editor_command_bus_init(EditorCommandBus *bus,
                                                Arena *arena,
                                                uint32_t capacity)
{
    if (bus == NULL || arena == NULL || capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(bus, 0, sizeof(*bus));
    bus->commands = (EditorCommand *)arena_alloc(arena,
                                                 (size_t)capacity * sizeof(EditorCommand),
                                                 _Alignof(EditorCommand));
    if (bus->commands == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    bus->arena = arena;
    bus->capacity = capacity;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_command_execute(EditorCommandBus *bus,
                                               const EditorCommand *command)
{
    EngineStatus status;
    if (bus == NULL || command == NULL || command->execute == NULL || command->undo == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (bus->cursor >= bus->capacity) return ENGINE_STATUS_OUT_OF_MEMORY;
    status = command->execute(command->user_data);
    if (status != ENGINE_STATUS_OK) return status;
    bus->commands[bus->cursor] = *command;
    bus->cursor += 1u;
    bus->count = bus->cursor;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_command_undo(EditorCommandBus *bus)
{
    if (bus == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    EngineStatus status;
    if (bus->cursor == 0u) return ENGINE_STATUS_INVALID_STATE;
    status = bus->commands[bus->cursor - 1u].undo(bus->commands[bus->cursor - 1u].user_data);
    if (status == ENGINE_STATUS_OK) bus->cursor -= 1u;
    return status;
}

EngineStatus ENGINE_CALL editor_command_redo(EditorCommandBus *bus)
{
    EngineStatus status;
    if (bus == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (bus->cursor >= bus->count) return ENGINE_STATUS_INVALID_STATE;
    status = bus->commands[bus->cursor].execute(bus->commands[bus->cursor].user_data);
    if (status == ENGINE_STATUS_OK) bus->cursor += 1u;
    return status;
}

int ENGINE_CALL editor_command_can_undo(const EditorCommandBus *bus)
{
    return bus != NULL && bus->cursor > 0u;
}

int ENGINE_CALL editor_command_can_redo(const EditorCommandBus *bus)
{
    return bus != NULL && bus->cursor < bus->count;
}

EngineStatus ENGINE_CALL editor_init(EditorState *editor,
                                    Arena *arena,
                                    uint32_t command_capacity,
                                    void *scene_data,
                                    size_t scene_size)
{
    EngineStatus status;
    if (editor == NULL || arena == NULL || (scene_data == NULL && scene_size > 0u)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(editor, 0, sizeof(*editor));
    status = editor_command_bus_init(&editor->commands, arena, command_capacity);
    if (status != ENGINE_STATUS_OK) return status;
    if (scene_size > 0u) {
        editor->edit_snapshot = arena_alloc(arena, scene_size, _Alignof(long double));
        if (editor->edit_snapshot == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    editor->mode = EDITOR_MODE_EDIT;
    editor->overlays = EDITOR_OVERLAY_GRID;
    editor->scene_data = scene_data;
    editor->scene_size = scene_size;
    editor->selection.layer = TILE_LAYER_GROUND;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_enter_play(EditorState *editor)
{
    if (editor == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    if (editor->scene_size > 0u) {
        memcpy(editor->edit_snapshot, editor->scene_data, editor->scene_size);
    }
    editor->mode = EDITOR_MODE_PLAY;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_pause(EditorState *editor)
{
    if (editor == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode != EDITOR_MODE_PLAY) return ENGINE_STATUS_INVALID_STATE;
    editor->mode = EDITOR_MODE_PAUSE;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_resume(EditorState *editor)
{
    if (editor == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode != EDITOR_MODE_PAUSE) return ENGINE_STATUS_INVALID_STATE;
    editor->mode = EDITOR_MODE_PLAY;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_step_frame(EditorState *editor,
                                          EditorStepCallback callback,
                                          void *user_data)
{
    if (editor == NULL || callback == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode != EDITOR_MODE_PAUSE) return ENGINE_STATUS_INVALID_STATE;
    callback(user_data);
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_advance(EditorState *editor,
                                       EditorStepCallback callback,
                                       void *user_data)
{
    if (editor == NULL || callback == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode != EDITOR_MODE_PLAY) return ENGINE_STATUS_INVALID_STATE;
    callback(user_data);
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_return_to_edit(EditorState *editor)
{
    if (editor == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode == EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    if (editor->scene_size > 0u) {
        memcpy(editor->scene_data, editor->edit_snapshot, editor->scene_size);
    }
    editor->mode = EDITOR_MODE_EDIT;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL editor_select_entity(EditorState *editor, Entity entity)
{
    if (editor == NULL) return;
    memset(&editor->selection, 0, sizeof(editor->selection));
    editor->selection.type = EDITOR_SELECTION_ENTITY;
    editor->selection.entity = entity;
    editor->selection.layer = TILE_LAYER_GROUND;
}

EngineStatus ENGINE_CALL editor_select_tile(EditorState *editor,
                                           TileLayer layer,
                                           int32_t x,
                                           int32_t y)
{
    if (editor == NULL || layer < 0 || layer >= TILE_LAYER_COUNT) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(&editor->selection, 0, sizeof(editor->selection));
    editor->selection.type = EDITOR_SELECTION_TILE;
    editor->selection.tile.x = x;
    editor->selection.tile.y = y;
    editor->selection.layer = layer;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL editor_clear_selection(EditorState *editor)
{
    if (editor != NULL) {
        memset(&editor->selection, 0, sizeof(editor->selection));
        editor->selection.layer = TILE_LAYER_GROUND;
    }
}

void ENGINE_CALL editor_set_overlay(EditorState *editor,
                                   EditorOverlay overlay,
                                   int enabled)
{
    if (editor == NULL || (overlay & ~(EDITOR_OVERLAY_GRID | EDITOR_OVERLAY_HITBOXES |
                                      EDITOR_OVERLAY_AI_PATHS | EDITOR_OVERLAY_TRIGGER_ZONES |
                                      EDITOR_OVERLAY_LIGHT_BOUNDS)) != 0) {
        return;
    }
    if (enabled) {
        editor->overlays |= (uint32_t)overlay;
    } else {
        editor->overlays &= ~(uint32_t)overlay;
    }
}

static EngineStatus editor_tile_apply(EditorTileCommand *command, const Tile *tile)
{
    EngineStatus status = tilemap_set(command->map, command->layer, command->x, command->y, tile);
    TileRect refresh;
    if (status != ENGINE_STATUS_OK) return status;
    refresh.x = command->x - 1;
    refresh.y = command->y - 1;
    refresh.width = 3;
    refresh.height = 3;
    return tilemap_process_visible_chunks(command->map, refresh) > 0u
               ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
}

static EngineStatus ENGINE_CALL editor_tile_execute(void *user_data)
{
    EditorTileCommand *command = (EditorTileCommand *)user_data;
    return editor_tile_apply(command, &command->next);
}

static EngineStatus ENGINE_CALL editor_tile_undo(void *user_data)
{
    EditorTileCommand *command = (EditorTileCommand *)user_data;
    return editor_tile_apply(command, &command->previous);
}

EngineStatus ENGINE_CALL editor_edit_tile(EditorState *editor,
                                         Tilemap *map,
                                         TileLayer layer,
                                         int32_t x,
                                         int32_t y,
                                         const Tile *tile)
{
    const Tile *previous;
    EditorTileCommand *payload;
    EditorCommand command;
    if (editor == NULL || map == NULL || tile == NULL || layer < 0 ||
        layer >= TILE_LAYER_COUNT || !tilemap_in_bounds(map, x, y)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    previous = tilemap_get_const(map, layer, x, y);
    if (previous == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (memcmp(previous, tile, sizeof(*tile)) == 0) return ENGINE_STATUS_OK;
    payload = (EditorTileCommand *)arena_alloc(editor->commands.arena, sizeof(*payload),
                                               _Alignof(EditorTileCommand));
    if (payload == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    payload->map = map;
    payload->layer = layer;
    payload->x = x;
    payload->y = y;
    payload->previous = *previous;
    payload->next = *tile;
    command.execute = editor_tile_execute;
    command.undo = editor_tile_undo;
    command.user_data = payload;
    return editor_command_execute(&editor->commands, &command);
}

EngineStatus ENGINE_CALL editor_undo(EditorState *editor)
{
    if (editor == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    return editor_command_undo(&editor->commands);
}

EngineStatus ENGINE_CALL editor_redo(EditorState *editor)
{
    if (editor == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    return editor_command_redo(&editor->commands);
}

EngineStatus ENGINE_CALL editor_project_write_json(const EditorState *editor,
                                                  char *output,
                                                  size_t output_capacity)
{
    EditorProjectData project;
    if (editor == NULL || output == NULL || output_capacity == 0u ||
        editor->selection.entity > (Entity)INT32_MAX) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    project.schema_version = 1;
    project.overlays = (int32_t)editor->overlays;
    project.selection_type = (int32_t)editor->selection.type;
    project.entity = (int32_t)editor->selection.entity;
    project.tile_x = editor->selection.tile.x;
    project.tile_y = editor->selection.tile.y;
    project.tile_layer = (int32_t)editor->selection.layer;
    return json_write_struct(&EDITOR_PROJECT_DESCRIPTOR, &project, output, output_capacity);
}

static EngineStatus editor_replace_file(const char *temporary, const char *path)
{
#ifdef _WIN32
    return MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)
               ? ENGINE_STATUS_OK
               : ENGINE_STATUS_FAILURE;
#else
    return rename(temporary, path) == 0 ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
#endif
}

EngineStatus ENGINE_CALL editor_save_project(const EditorState *editor,
                                            const char *path)
{
    char json[EDITOR_JSON_CAPACITY];
    char temporary[1024];
    size_t path_length;
    size_t json_length;
    FILE *file;
    EngineStatus status;
    EngineStatus result = ENGINE_STATUS_OK;
    if (path == NULL || path[0] == '\0') return ENGINE_STATUS_INVALID_ARGUMENT;
    status = editor_project_write_json(editor, json, sizeof(json));
    if (status != ENGINE_STATUS_OK) return status;
    path_length = strlen(path);
    if (path_length + 5u > sizeof(temporary)) return ENGINE_STATUS_INVALID_ARGUMENT;
    memcpy(temporary, path, path_length);
    memcpy(temporary + path_length, ".tmp", 5u);
    json_length = strlen(json);
    file = fopen(temporary, "wb");
    if (file == NULL) return ENGINE_STATUS_FAILURE;
    if (fwrite(json, 1u, json_length, file) != json_length || fflush(file) != 0) {
        result = ENGINE_STATUS_FAILURE;
    }
    if (fclose(file) != 0) result = ENGINE_STATUS_FAILURE;
    if (result == ENGINE_STATUS_OK) result = editor_replace_file(temporary, path);
    if (result != ENGINE_STATUS_OK) remove(temporary);
    return result;
}
