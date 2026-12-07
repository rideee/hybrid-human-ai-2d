/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor.h"
#include "engine/json.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "CHECK FAILED: %s (%s:%d)\n",                   \
                    #condition, __FILE__, __LINE__);                           \
            return 1;                                                          \
        }                                                                      \
    } while (0)

typedef struct TestScene {
    uint32_t ticks;
    int32_t health;
} TestScene;

typedef struct ValueCommand {
    int32_t *value;
    int32_t next;
    int32_t previous;
} ValueCommand;

static EngineStatus ENGINE_CALL value_execute(void *user_data)
{
    ValueCommand *command = (ValueCommand *)user_data;
    *command->value = command->next;
    return ENGINE_STATUS_OK;
}

static EngineStatus ENGINE_CALL value_undo(void *user_data)
{
    ValueCommand *command = (ValueCommand *)user_data;
    *command->value = command->previous;
    return ENGINE_STATUS_OK;
}

static void ENGINE_CALL scene_tick(void *user_data)
{
    TestScene *scene = (TestScene *)user_data;
    scene->ticks += 1u;
    scene->health -= 1;
}

static int test_commands_and_modes(void)
{
    Arena arena;
    Tilemap map;
    EditorState editor;
    TestScene scene;
    Tile tile;
    const Tile *current;
    ValueCommand payload;
    EditorCommand command;
    CHECK(arena_init(&arena, 262144u) == ENGINE_STATUS_OK);
    CHECK(tilemap_init(&map, &arena, 4u, 4u, 2u) == ENGINE_STATUS_OK);
    scene.ticks = 7u;
    scene.health = 100;
    CHECK(editor_init(&editor, &arena, 4u, &scene, sizeof(scene)) == ENGINE_STATUS_OK);
    memset(&tile, 0, sizeof(tile));
    tile.id = 1u;
    tile.mask = TILE_MASK_SOLID;
    CHECK(editor_edit_tile(&editor, &map, TILE_LAYER_GROUND, 2, 3, &tile) == ENGINE_STATUS_OK);
    current = tilemap_get_const(&map, TILE_LAYER_GROUND, 2, 3);
    CHECK(current != NULL && current->id == 1u && current->mask == TILE_MASK_SOLID);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 2, 3)->id == 0u);
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 2, 3)->id == 1u);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    tile.id = 2u;
    CHECK(editor_edit_tile(&editor, &map, TILE_LAYER_GROUND, 2, 3, &tile) == ENGINE_STATUS_OK);
    CHECK(!editor_command_can_redo(&editor.commands));
    CHECK(editor_command_redo(&editor.commands) == ENGINE_STATUS_INVALID_STATE);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 2, 3)->id == 2u);

    payload.value = &scene.health;
    payload.previous = scene.health;
    payload.next = 75;
    command.execute = value_execute;
    command.undo = value_undo;
    command.user_data = &payload;
    CHECK(editor_command_execute(&editor.commands, &command) == ENGINE_STATUS_OK);
    CHECK(scene.health == 75);
    CHECK(editor_command_undo(&editor.commands) == ENGINE_STATUS_OK && scene.health == 100);
    CHECK(editor_command_redo(&editor.commands) == ENGINE_STATUS_OK && scene.health == 75);

    CHECK(editor_enter_play(&editor) == ENGINE_STATUS_OK);
    CHECK(editor_edit_tile(&editor, &map, TILE_LAYER_GROUND, 0, 0, &tile) ==
          ENGINE_STATUS_INVALID_STATE);
    CHECK(editor_advance(&editor, scene_tick, &scene) == ENGINE_STATUS_OK);
    CHECK(editor_advance(&editor, scene_tick, &scene) == ENGINE_STATUS_OK);
    CHECK(scene.ticks == 9u && scene.health == 73);
    CHECK(editor_pause(&editor) == ENGINE_STATUS_OK);
    CHECK(editor_step_frame(&editor, scene_tick, &scene) == ENGINE_STATUS_OK);
    CHECK(scene.ticks == 10u && scene.health == 72);
    CHECK(editor_resume(&editor) == ENGINE_STATUS_OK);
    CHECK(editor_return_to_edit(&editor) == ENGINE_STATUS_OK);
    CHECK(editor.mode == EDITOR_MODE_EDIT && scene.ticks == 7u && scene.health == 75);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 2, 3)->id == 2u);
    CHECK(editor_command_can_undo(&editor.commands));
    arena_free(&arena);
    return 0;
}

static int test_selection_overlays_and_save(void)
{
    const char *path = "test_editor_project.json";
    Arena arena;
    EditorState editor;
    EditorProjectData restored;
    char first[1024];
    char second[1024];
    char file_json[1024];
    FILE *file;
    size_t length;
    CHECK(arena_init(&arena, 131072u) == ENGINE_STATUS_OK);
    CHECK(editor_init(&editor, &arena, 2u, NULL, 0u) == ENGINE_STATUS_OK);
    editor_select_entity(&editor, 42u);
    CHECK(editor.selection.type == EDITOR_SELECTION_ENTITY && editor.selection.entity == 42u);
    CHECK(editor_select_tile(&editor, TILE_LAYER_PROPS, 3, 4) == ENGINE_STATUS_OK);
    CHECK(editor.selection.type == EDITOR_SELECTION_TILE && editor.selection.tile.x == 3);
    CHECK(editor.selection.tile.y == 4 && editor.selection.layer == TILE_LAYER_PROPS);
    editor_set_overlay(&editor, EDITOR_OVERLAY_GRID, 0);
    editor_set_overlay(&editor, EDITOR_OVERLAY_HITBOXES, 1);
    editor_set_overlay(&editor, EDITOR_OVERLAY_AI_PATHS, 1);
    editor_set_overlay(&editor, EDITOR_OVERLAY_TRIGGER_ZONES, 1);
    editor_set_overlay(&editor, EDITOR_OVERLAY_LIGHT_BOUNDS, 1);
    CHECK(editor.overlays == 30u);
    CHECK(editor_project_write_json(&editor, first, sizeof(first)) == ENGINE_STATUS_OK);
    CHECK(editor_project_write_json(&editor, second, sizeof(second)) == ENGINE_STATUS_OK);
    CHECK(strcmp(first, second) == 0);
    CHECK(strstr(first, "\"entity\":0") != NULL);
    CHECK(strstr(first, "\"overlays\":30") != NULL);
    CHECK(strstr(first, "\"tile_layer\":1") != NULL);
    CHECK(json_read_struct(&EDITOR_PROJECT_DESCRIPTOR, first, strlen(first), &restored) ==
          ENGINE_STATUS_OK);
    CHECK(restored.schema_version == 1 && restored.selection_type == EDITOR_SELECTION_TILE);
    CHECK(restored.tile_x == 3 && restored.tile_y == 4 && restored.overlays == 30);
    CHECK(editor_save_project(&editor, path) == ENGINE_STATUS_OK);
    file = fopen(path, "rb");
    CHECK(file != NULL);
    length = fread(file_json, 1u, sizeof(file_json) - 1u, file);
    CHECK(fclose(file) == 0);
    file_json[length] = '\0';
    CHECK(strcmp(first, file_json) == 0);
    CHECK(strstr(first, "\"entity\"") < strstr(first, "\"overlays\""));
    CHECK(strstr(first, "\"overlays\"") < strstr(first, "\"schema_version\""));
    editor_clear_selection(&editor);
    CHECK(editor.selection.type == EDITOR_SELECTION_NONE);
    remove(path);
    arena_free(&arena);
    return 0;
}

int main(void)
{
    CHECK(test_commands_and_modes() == 0);
    CHECK(test_selection_overlays_and_save() == 0);
    puts("editor headless tests passed");
    return 0;
}
