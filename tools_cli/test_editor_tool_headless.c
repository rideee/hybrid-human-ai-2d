/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor_tool.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "CHECK FAILED: %s (%s:%d)\n", #condition, __FILE__, __LINE__); \
        return 1; \
    } \
} while (0)

typedef struct TestTool {
    int init_calls;
    int gui_calls;
    int shutdown_calls;
    int fail_init;
} TestTool;

static EngineStatus ENGINE_CALL test_tool_init(EditorToolContext *context, void *user_data)
{
    TestTool *tool = (TestTool *)user_data;
    if (context == NULL || context->editor == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    tool->init_calls += 1;
    return tool->fail_init ? ENGINE_STATUS_FAILURE : ENGINE_STATUS_OK;
}

static void ENGINE_CALL test_tool_gui(EditorToolContext *context, void *user_data)
{
    TestTool *tool = (TestTool *)user_data;
    (void)context;
    tool->gui_calls += 1;
}

static void ENGINE_CALL test_tool_shutdown(EditorToolContext *context, void *user_data)
{
    TestTool *tool = (TestTool *)user_data;
    (void)context;
    tool->shutdown_calls += 1;
}

static EditorTool make_test_tool(const char *name, TestTool *data)
{
    EditorTool tool;
    memset(&tool, 0, sizeof(tool));
    tool.name = name;
    tool.on_init = test_tool_init;
    tool.on_gui = test_tool_gui;
    tool.on_shutdown = test_tool_shutdown;
    tool.user_data = data;
    return tool;
}

static TriggerSwitchRelation make_relation(Entity source, Entity gate, uint32_t flag,
                                           TriggerSwitchKind kind, int inverted)
{
    TriggerSwitchRelation relation;
    memset(&relation, 0, sizeof(relation));
    relation.source = source;
    relation.gate = gate;
    relation.flag_index = flag;
    relation.kind = kind;
    relation.inverted = inverted;
    return relation;
}

static int test_registry_lifecycle(void)
{
    Arena arena;
    EditorState editor;
    EditorToolRegistry registry;
    EditorToolContext context;
    EditorTool first_tool;
    EditorTool second_tool;
    TestTool first;
    TestTool second;
    memset(&first, 0, sizeof(first));
    memset(&second, 0, sizeof(second));
    memset(&context, 0, sizeof(context));
    CHECK(arena_init(&arena, 262144u) == ENGINE_STATUS_OK);
    CHECK(editor_init(&editor, &arena, 4u, NULL, 0u) == ENGINE_STATUS_OK);
    context.editor = &editor;
    CHECK(editor_tool_registry_init(&registry, &arena, 2u, &context) == ENGINE_STATUS_OK);
    first_tool = make_test_tool("first", &first);
    second_tool = make_test_tool("second", &second);
    CHECK(editor_tool_register(&registry, &first_tool) == ENGINE_STATUS_OK);
    CHECK(editor_tool_register(&registry, &second_tool) == ENGINE_STATUS_OK);
    CHECK(first.init_calls == 1 && second.init_calls == 1 && registry.count == 2u);
    CHECK(editor_tool_register(&registry, &first_tool) == ENGINE_STATUS_INVALID_ARGUMENT);
    editor_tool_run_gui(&registry);
    CHECK(first.gui_calls == 1 && second.gui_calls == 1);
    editor_tool_registry_shutdown(&registry);
    CHECK(first.shutdown_calls == 1 && second.shutdown_calls == 1 && registry.count == 0u);
    editor_tool_registry_shutdown(&registry);
    CHECK(first.shutdown_calls == 1 && second.shutdown_calls == 1);
    CHECK(editor_tool_registry_init(&registry, &arena, 2u, &context) == ENGINE_STATUS_OK);
    second.fail_init = 1;
    CHECK(editor_tool_register(&registry, &second_tool) == ENGINE_STATUS_FAILURE);
    CHECK(registry.count == 0u && second.shutdown_calls == 1);
    CHECK(editor_tool_register(&registry, &first_tool) == ENGINE_STATUS_OK);
    editor_tool_registry_shutdown(&registry);
    CHECK(first.shutdown_calls == 2);
    arena_free(&arena);
    return 0;
}

static int test_trigger_switch_json_and_play(void)
{
    Arena arena;
    Arena loaded_arena;
    EditorState editor;
    TriggerSwitchGraph graph;
    TriggerSwitchGraph loaded;
    TriggerSwitchRelation lever;
    TriggerSwitchRelation plate;
    TriggerSwitchRelation order_before[2];
    EventQueue events;
    WorldFlags flags;
    Ecs ecs;
    Entity lever_entity;
    Entity plate_entity;
    Entity gate_entity;
    Entity second_gate;
    uint32_t lever_id;
    char first_json[2048];
    char second_json[2048];
    CHECK(arena_init(&arena, 512u * 1024u) == ENGINE_STATUS_OK);
    CHECK(arena_init(&loaded_arena, 128u * 1024u) == ENGINE_STATUS_OK);
    CHECK(ecs_init(&ecs, &arena, 8u, 1u) == ENGINE_STATUS_OK);
    lever_entity = ecs_create_entity(&ecs);
    plate_entity = ecs_create_entity(&ecs);
    gate_entity = ecs_create_entity(&ecs);
    second_gate = ecs_create_entity(&ecs);
    CHECK(lever_entity != 0u && plate_entity != 0u && gate_entity != 0u && second_gate != 0u);
    CHECK(editor_init(&editor, &arena, 16u, NULL, 0u) == ENGINE_STATUS_OK);
    CHECK(trigger_switch_init(&graph, &arena, 4u) == ENGINE_STATUS_OK);
    lever = make_relation(lever_entity, gate_entity, 7u, TRIGGER_SWITCH_LEVER, 0);
    plate = make_relation(plate_entity, second_gate, 8u, TRIGGER_SWITCH_PRESSURE_PLATE, 1);
    CHECK(trigger_switch_add(&editor, &graph, &lever, &lever_id) == ENGINE_STATUS_OK);
    CHECK(lever_id == 1u && graph.count == 1u);
    CHECK(trigger_switch_add(&editor, &graph, &lever, NULL) == ENGINE_STATUS_INVALID_STATE);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK && graph.count == 0u && graph.next_id == 1u);
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK && graph.count == 1u && graph.next_id == 2u);
    CHECK(trigger_switch_add(&editor, &graph, &plate, NULL) == ENGINE_STATUS_OK);
    memcpy(order_before, graph.relations, sizeof(order_before));
    CHECK(trigger_switch_remove(&editor, &graph, lever_id) == ENGINE_STATUS_OK);
    CHECK(graph.count == 1u && graph.relations[0].id == 2u);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(graph.count == 2u && memcmp(order_before, graph.relations, sizeof(order_before)) == 0);
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK && graph.count == 1u);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(trigger_switch_validate(&graph, &ecs) == ENGINE_STATUS_OK);
    CHECK(trigger_switch_write_json(&graph, first_json, sizeof(first_json)) == ENGINE_STATUS_OK);
    CHECK(trigger_switch_write_json(&graph, second_json, sizeof(second_json)) == ENGINE_STATUS_OK);
    CHECK(strcmp(first_json, second_json) == 0);
    CHECK(strstr(first_json, "\"flag_index\":7") != NULL);
    CHECK(strstr(first_json, "\"relations\"") < strstr(first_json, "\"schema_version\""));
    CHECK(trigger_switch_load_json(&loaded, &loaded_arena, first_json, strlen(first_json), &ecs) ==
          ENGINE_STATUS_OK);
    CHECK(loaded.count == graph.count && loaded.next_id == graph.next_id);
    CHECK(memcmp(loaded.relations, graph.relations, graph.count * sizeof(TriggerSwitchRelation)) == 0);
    CHECK(trigger_switch_save(&graph, "test_trigger_switch.json") == ENGINE_STATUS_OK);
    CHECK(remove("test_trigger_switch.json") == 0);
    first_json[0] = '!';
    CHECK(trigger_switch_load_json(&loaded, &loaded_arena, first_json, strlen(first_json), &ecs) ==
          ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(event_queue_init(&events, &arena, 8u) == ENGINE_STATUS_OK);
    world_flags_clear(&flags);
    CHECK(editor_enter_play(&editor) == ENGINE_STATUS_OK);
    CHECK(trigger_switch_add(&editor, &graph, &plate, NULL) == ENGINE_STATUS_INVALID_STATE);
    CHECK(event_publish(&events, ENGINE_EVENT_INTERACTION, 10u, lever_entity, 0u, 0, 0u) ==
          ENGINE_STATUS_OK);
    CHECK(trigger_switch_update(&graph, &events, &flags) == ENGINE_STATUS_OK);
    CHECK(world_flags_get(&flags, 7u) == 1);
    CHECK(event_pending_count(&events) == 1u);
    CHECK(event_peek(&events)->type == ENGINE_EVENT_SWITCH);
    CHECK(event_peek(&events)->target == gate_entity && event_peek(&events)->value == 1);
    CHECK(trigger_switch_update(&graph, &events, &flags) == ENGINE_STATUS_OK);
    CHECK(world_flags_get(&flags, 7u) == 1 && event_pending_count(&events) == 0u);
    CHECK(event_publish(&events, ENGINE_EVENT_TRIGGER, 11u, plate_entity, 0u, 1, 0u) ==
          ENGINE_STATUS_OK);
    CHECK(trigger_switch_update(&graph, &events, &flags) == ENGINE_STATUS_OK);
    CHECK(world_flags_get(&flags, 8u) == 0);
    CHECK(event_pending_count(&events) == 1u && event_peek(&events)->target == second_gate);
    CHECK(event_peek(&events)->value == 0);
    CHECK(editor_return_to_edit(&editor) == ENGINE_STATUS_OK);
    CHECK(ecs_destroy_entity(&ecs, gate_entity) == ENGINE_STATUS_OK);
    CHECK(trigger_switch_validate(&graph, &ecs) == ENGINE_STATUS_VALIDATION_ERROR);
    arena_free(&loaded_arena);
    arena_free(&arena);
    return 0;
}

static int test_reference_tool_selection(void)
{
    Arena arena;
    EditorState editor;
    EditorToolRegistry registry;
    EditorToolContext context;
    EditorTool tool;
    TriggerSwitchTool data;
    TriggerSwitchGraph graph;
    Ecs ecs;
    Entity source;
    Entity gate;
    memset(&data, 0, sizeof(data));
    memset(&context, 0, sizeof(context));
    CHECK(arena_init(&arena, 262144u) == ENGINE_STATUS_OK);
    CHECK(ecs_init(&ecs, &arena, 4u, 1u) == ENGINE_STATUS_OK);
    source = ecs_create_entity(&ecs);
    gate = ecs_create_entity(&ecs);
    CHECK(editor_init(&editor, &arena, 4u, NULL, 0u) == ENGINE_STATUS_OK);
    CHECK(trigger_switch_init(&graph, &arena, 2u) == ENGINE_STATUS_OK);
    data.graph = &graph;
    data.ecs = &ecs;
    context.editor = &editor;
    context.ecs = &ecs;
    CHECK(editor_tool_registry_init(&registry, &arena, 1u, &context) == ENGINE_STATUS_OK);
    editor_tool_trigger_switch(&tool, &data);
    CHECK(editor_tool_register(&registry, &tool) == ENGINE_STATUS_OK);
    editor_select_entity(&editor, source);
    editor_tool_run_gui(&registry);
    CHECK(data.selected_source == source && data.selected_gate == 0u && data.gui_calls == 1u);
    editor_select_entity(&editor, gate);
    editor_tool_run_gui(&registry);
    CHECK(data.selected_source == source && data.selected_gate == gate && data.gui_calls == 2u);
    editor_tool_registry_shutdown(&registry);
    CHECK(data.shutdown_calls == 1u && data.selected_source == 0u && data.selected_gate == 0u);
    arena_free(&arena);
    return 0;
}

int main(void)
{
    CHECK(test_registry_lifecycle() == 0);
    CHECK(test_trigger_switch_json_and_play() == 0);
    CHECK(test_reference_tool_selection() == 0);
    puts("editor tool and trigger switch headless tests passed");
    return 0;
}
