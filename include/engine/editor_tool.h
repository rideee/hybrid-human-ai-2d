/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_EDITOR_TOOL_H
#define ENGINE_EDITOR_TOOL_H

#include "engine/editor.h"
#include "engine/events.h"

typedef struct EditorGizmos {
    void *user_data;
    void (ENGINE_CALL *draw_line)(void *user_data, Vector2 from, Vector2 to, Color color);
    void (ENGINE_CALL *draw_rect)(void *user_data, Vector2 minimum, Vector2 maximum, Color color);
} EditorGizmos;

typedef struct EditorToolContext {
    void *engine_context;
    EditorState *editor;
    Ecs *ecs;
    EditorInspector *reflection;
    EditorGizmos *gizmos;
    Tilemap *tilemap;
} EditorToolContext;

typedef struct EditorTool {
    const char *name;
    EngineStatus (ENGINE_CALL *on_init)(EditorToolContext *context, void *user_data);
    void (ENGINE_CALL *on_gui)(EditorToolContext *context, void *user_data);
    void (ENGINE_CALL *on_shutdown)(EditorToolContext *context, void *user_data);
    void *user_data;
} EditorTool;

typedef struct EditorToolRegistry {
    Arena *arena;
    EditorToolContext context;
    EditorTool *tools;
    uint32_t capacity;
    uint32_t count;
} EditorToolRegistry;

EngineStatus ENGINE_CALL editor_tool_registry_init(EditorToolRegistry *registry,
                                                  Arena *arena,
                                                  uint32_t capacity,
                                                  const EditorToolContext *context);
EngineStatus ENGINE_CALL editor_tool_register(EditorToolRegistry *registry,
                                             const EditorTool *tool);
void ENGINE_CALL editor_tool_run_gui(EditorToolRegistry *registry);
void ENGINE_CALL editor_tool_registry_shutdown(EditorToolRegistry *registry);

typedef enum TriggerSwitchKind {
    TRIGGER_SWITCH_LEVER = 0,
    TRIGGER_SWITCH_PRESSURE_PLATE = 1
} TriggerSwitchKind;

typedef struct TriggerSwitchRelation {
    uint32_t id;
    Entity source;
    Entity gate;
    uint32_t flag_index;
    int32_t kind;
    int32_t inverted;
} TriggerSwitchRelation;

typedef struct TriggerSwitchGraph {
    Arena *arena;
    TriggerSwitchRelation *relations;
    uint32_t capacity;
    uint32_t count;
    uint32_t next_id;
} TriggerSwitchGraph;

typedef struct TriggerSwitchTool {
    TriggerSwitchGraph *graph;
    Ecs *ecs;
    Entity selected_source;
    Entity selected_gate;
    uint32_t flag_index;
    int32_t kind;
    int32_t inverted;
    uint32_t gui_calls;
    uint32_t shutdown_calls;
} TriggerSwitchTool;

EngineStatus ENGINE_CALL trigger_switch_init(TriggerSwitchGraph *graph,
                                            Arena *arena,
                                            uint32_t capacity);
EngineStatus ENGINE_CALL trigger_switch_add(EditorState *editor,
                                           TriggerSwitchGraph *graph,
                                           const TriggerSwitchRelation *relation,
                                           uint32_t *relation_id);
EngineStatus ENGINE_CALL trigger_switch_remove(EditorState *editor,
                                              TriggerSwitchGraph *graph,
                                              uint32_t relation_id);
EngineStatus ENGINE_CALL trigger_switch_validate(const TriggerSwitchGraph *graph,
                                                const Ecs *ecs);
EngineStatus ENGINE_CALL trigger_switch_update(TriggerSwitchGraph *graph,
                                              EventQueue *events,
                                              WorldFlags *flags);
EngineStatus ENGINE_CALL trigger_switch_write_json(const TriggerSwitchGraph *graph,
                                                  char *output,
                                                  size_t output_capacity);
EngineStatus ENGINE_CALL trigger_switch_load_json(TriggerSwitchGraph *graph,
                                                 Arena *arena,
                                                 const char *json,
                                                 size_t length,
                                                 const Ecs *ecs);
EngineStatus ENGINE_CALL trigger_switch_save(const TriggerSwitchGraph *graph,
                                            const char *path);
void ENGINE_CALL editor_tool_trigger_switch(EditorTool *tool,
                                           TriggerSwitchTool *user_data);

#endif /* ENGINE_EDITOR_TOOL_H */
