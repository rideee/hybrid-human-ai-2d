/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_EDITOR_H
#define ENGINE_EDITOR_H

#include "engine/arena.h"
#include "engine/ecs.h"
#include "engine/reflection.h"
#include "engine/tilemap.h"
#include "engine/types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum EditorMode {
    EDITOR_MODE_EDIT = 0,
    EDITOR_MODE_PLAY = 1,
    EDITOR_MODE_PAUSE = 2
} EditorMode;

typedef enum EditorSelectionType {
    EDITOR_SELECTION_NONE = 0,
    EDITOR_SELECTION_ENTITY = 1,
    EDITOR_SELECTION_TILE = 2
} EditorSelectionType;

typedef enum EditorOverlay {
    EDITOR_OVERLAY_GRID = 1u << 0,
    EDITOR_OVERLAY_HITBOXES = 1u << 1,
    EDITOR_OVERLAY_AI_PATHS = 1u << 2,
    EDITOR_OVERLAY_TRIGGER_ZONES = 1u << 3,
    EDITOR_OVERLAY_LIGHT_BOUNDS = 1u << 4
} EditorOverlay;

typedef struct EditorSelection {
    EditorSelectionType type;
    Entity entity;
    TilePoint tile;
    TileLayer layer;
} EditorSelection;

typedef EngineStatus (ENGINE_CALL *EditorCommandAction)(void *user_data);

typedef enum EditorBrushType {
    EDITOR_BRUSH_SINGLE = 0,
    EDITOR_BRUSH_RECTANGLE = 1,
    EDITOR_BRUSH_FLOOD_FILL = 2,
    EDITOR_BRUSH_ERASER = 3,
    EDITOR_BRUSH_PREFAB = 4
} EditorBrushType;

typedef struct EditorPrefab {
    Tile layers[TILE_LAYER_COUNT];
} EditorPrefab;

typedef struct EditorComponentBinding {
    uint32_t component_id;
    const StructDescriptor *descriptor;
    const void *defaults;
} EditorComponentBinding;

typedef struct EditorInspector {
    Ecs *ecs;
    EditorComponentBinding *bindings;
    uint32_t capacity;
    uint32_t count;
} EditorInspector;

typedef union EditorFieldValue {
    int32_t integer;
    float floating;
    bool boolean;
    const char *string;
    Vector2 vector;
    Color color;
} EditorFieldValue;

typedef struct EditorCommand {
    EditorCommandAction execute;
    EditorCommandAction undo;
    void *user_data;
} EditorCommand;

typedef struct EditorCommandBus {
    Arena *arena;
    EditorCommand *commands;
    uint32_t capacity;
    uint32_t count;
    uint32_t cursor;
} EditorCommandBus;

typedef void (ENGINE_CALL *EditorStepCallback)(void *user_data);

typedef struct EditorState {
    EditorMode mode;
    EditorSelection selection;
    uint32_t overlays;
    EditorCommandBus commands;
    void *scene_data;
    size_t scene_size;
    void *edit_snapshot;
} EditorState;

typedef struct EditorProjectData {
    int32_t schema_version;
    int32_t overlays;
    int32_t selection_type;
    int32_t entity;
    int32_t tile_x;
    int32_t tile_y;
    int32_t tile_layer;
} EditorProjectData;

extern const StructDescriptor EDITOR_PROJECT_DESCRIPTOR;

EngineStatus ENGINE_CALL editor_command_bus_init(EditorCommandBus *bus,
                                                Arena *arena,
                                                uint32_t capacity);
EngineStatus ENGINE_CALL editor_command_execute(EditorCommandBus *bus,
                                               const EditorCommand *command);
EngineStatus ENGINE_CALL editor_command_undo(EditorCommandBus *bus);
EngineStatus ENGINE_CALL editor_command_redo(EditorCommandBus *bus);
int ENGINE_CALL editor_command_can_undo(const EditorCommandBus *bus);
int ENGINE_CALL editor_command_can_redo(const EditorCommandBus *bus);

EngineStatus ENGINE_CALL editor_init(EditorState *editor,
                                    Arena *arena,
                                    uint32_t command_capacity,
                                    void *scene_data,
                                    size_t scene_size);
EngineStatus ENGINE_CALL editor_enter_play(EditorState *editor);
EngineStatus ENGINE_CALL editor_pause(EditorState *editor);
EngineStatus ENGINE_CALL editor_resume(EditorState *editor);
EngineStatus ENGINE_CALL editor_step_frame(EditorState *editor,
                                          EditorStepCallback callback,
                                          void *user_data);
EngineStatus ENGINE_CALL editor_advance(EditorState *editor,
                                       EditorStepCallback callback,
                                       void *user_data);
EngineStatus ENGINE_CALL editor_return_to_edit(EditorState *editor);
void ENGINE_CALL editor_select_entity(EditorState *editor, Entity entity);
EngineStatus ENGINE_CALL editor_select_tile(EditorState *editor,
                                           TileLayer layer,
                                           int32_t x,
                                           int32_t y);
void ENGINE_CALL editor_clear_selection(EditorState *editor);
void ENGINE_CALL editor_set_overlay(EditorState *editor,
                                   EditorOverlay overlay,
                                   int enabled);
EngineStatus ENGINE_CALL editor_edit_tile(EditorState *editor,
                                         Tilemap *map,
                                         TileLayer layer,
                                         int32_t x,
                                         int32_t y,
                                         const Tile *tile);
/* Applies a complete brush stroke as one undoable command. */
EngineStatus ENGINE_CALL editor_apply_brush(EditorState *editor,
                                           Tilemap *map,
                                           EditorBrushType brush,
                                           TileLayer layer,
                                           TilePoint start,
                                           TilePoint end,
                                           const Tile *tile,
                                           const EditorPrefab *prefab,
                                           uint32_t *changed_tiles);
/* Pipette only copies view data and never modifies history. */
EngineStatus ENGINE_CALL editor_pick_tile(const Tilemap *map,
                                         TileLayer layer,
                                         TilePoint point,
                                         Tile *output);
EngineStatus ENGINE_CALL editor_map_write_json(const Tilemap *map,
                                              char *output,
                                              size_t output_capacity);
EngineStatus ENGINE_CALL editor_map_load_json(Tilemap *map,
                                             Arena *arena,
                                             const char *json,
                                             size_t length);
EngineStatus ENGINE_CALL editor_save_map(const Tilemap *map,
                                        const char *path);

EngineStatus ENGINE_CALL editor_inspector_init(EditorInspector *inspector,
                                              Arena *arena,
                                              Ecs *ecs,
                                              uint32_t component_capacity);
EngineStatus ENGINE_CALL editor_inspector_register(EditorInspector *inspector,
                                                  uint32_t component_id,
                                                  const StructDescriptor *descriptor,
                                                  const void *defaults);
const EditorComponentBinding *ENGINE_CALL editor_inspector_binding(
    const EditorInspector *inspector, uint32_t component_id);
EngineStatus ENGINE_CALL editor_inspector_edit_field(EditorState *editor,
                                                    const EditorInspector *inspector,
                                                    Entity entity,
                                                    uint32_t component_id,
                                                    size_t field_index,
                                                    const EditorFieldValue *value);
EngineStatus ENGINE_CALL editor_inspector_add_component(EditorState *editor,
                                                       const EditorInspector *inspector,
                                                       Entity entity,
                                                       uint32_t component_id);
EngineStatus ENGINE_CALL editor_inspector_remove_component(EditorState *editor,
                                                          const EditorInspector *inspector,
                                                          Entity entity,
                                                          uint32_t component_id);
EngineStatus ENGINE_CALL editor_inspector_delete_entity(EditorState *editor,
                                                       EditorInspector *inspector,
                                                       Entity entity);
EngineStatus ENGINE_CALL editor_undo(EditorState *editor);
EngineStatus ENGINE_CALL editor_redo(EditorState *editor);

EngineStatus ENGINE_CALL editor_project_write_json(const EditorState *editor,
                                                  char *output,
                                                  size_t output_capacity);
EngineStatus ENGINE_CALL editor_save_project(const EditorState *editor,
                                            const char *path);

#endif /* ENGINE_EDITOR_H */
