/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "CHECK FAILED: %s (%s:%d)\n", #condition, __FILE__, __LINE__); \
        return 1; \
    } \
} while (0)

#define TEST_COMPONENT 7u

typedef struct TestComponent {
    int32_t health;
    float speed;
    bool active;
    Vector2 position;
    Color tint;
    int32_t mode;
    char name[16];
} TestComponent;

static const char *const TEST_MODES[] = {"idle", "walk", "run"};
static const FieldDescriptor TEST_FIELDS[] = {
    {"health", FIELD_TYPE_INT, offsetof(TestComponent, health), sizeof(int32_t), 0.0, 100.0, NULL, 0u},
    {"speed", FIELD_TYPE_FLOAT, offsetof(TestComponent, speed), sizeof(float), 0.0, 20.0, NULL, 0u},
    {"active", FIELD_TYPE_BOOL, offsetof(TestComponent, active), sizeof(bool), 0.0, 1.0, NULL, 0u},
    {"position", FIELD_TYPE_VEC2, offsetof(TestComponent, position), sizeof(Vector2), -50.0, 50.0, NULL, 0u},
    {"tint", FIELD_TYPE_COLOR, offsetof(TestComponent, tint), sizeof(Color), 0.0, 255.0, NULL, 0u},
    {"mode", FIELD_TYPE_ENUM, offsetof(TestComponent, mode), sizeof(int32_t), 0.0, 2.0, TEST_MODES, 3u},
    {"name", FIELD_TYPE_STRING, offsetof(TestComponent, name), sizeof(((TestComponent *)0)->name), 0.0, 0.0, NULL, 0u}
};
static const StructDescriptor TEST_DESCRIPTOR = {
    "TestComponent", sizeof(TestComponent), ENGINE_ARRAY_COUNT(TEST_FIELDS), TEST_FIELDS
};

static Tile make_tile(uint32_t id, uint16_t mask)
{
    Tile tile;
    memset(&tile, 0, sizeof(tile));
    tile.id = id;
    tile.mask = mask;
    return tile;
}

static int test_brushes_and_map_json(void)
{
    Arena arena;
    Arena loaded_arena;
    Tilemap map;
    Tilemap loaded;
    EditorState editor;
    EditorPrefab prefab;
    Tile solid = make_tile(1u, TILE_MASK_SOLID);
    Tile water = make_tile(2u, TILE_MASK_WATER);
    Tile picked;
    TilePoint start = {2, 2};
    TilePoint end = {5, 6};
    uint32_t changed = 0u;
    uint32_t cursor;
    uint32_t index;
    char *first;
    char *second;
    CHECK(arena_init(&arena, 4u * 1024u * 1024u) == ENGINE_STATUS_OK);
    CHECK(arena_init(&loaded_arena, 1024u * 1024u) == ENGINE_STATUS_OK);
    first = (char *)arena_alloc(&loaded_arena, 65536u, _Alignof(char));
    second = (char *)arena_alloc(&loaded_arena, 65536u, _Alignof(char));
    CHECK(first != NULL && second != NULL);
    CHECK(tilemap_init(&map, &arena, 8u, 8u, 2u) == ENGINE_STATUS_OK);
    CHECK(editor_init(&editor, &arena, 32u, NULL, 0u) == ENGINE_STATUS_OK);
    CHECK(editor_edit_tile(&editor, &map, TILE_LAYER_GROUND, 0, 0, &solid) == ENGINE_STATUS_OK);
    cursor = editor.commands.cursor;
    CHECK(editor_apply_brush(&editor, &map, EDITOR_BRUSH_FLOOD_FILL, TILE_LAYER_GROUND,
                             start, start, &water, NULL, &changed) == ENGINE_STATUS_OK);
    CHECK(changed == 63u && editor.commands.cursor == cursor + 1u);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 7, 7)->id == 2u);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 0, 0)->id == 1u);
    for (index = 0u; index < map.chunks_x * map.chunks_y; ++index) {
        CHECK(map.dirty_chunks[index] == 0u);
    }
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 7, 7)->id == 0u);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 0, 0)->id == 1u);
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 7, 7)->id == 2u);
    CHECK(editor_apply_brush(&editor, &map, EDITOR_BRUSH_RECTANGLE, TILE_LAYER_GROUND,
                             start, end, &solid, NULL, &changed) == ENGINE_STATUS_OK);
    CHECK(changed == 20u && tilemap_get_const(&map, TILE_LAYER_GROUND, 5, 6)->id == 1u);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 5, 6)->id == 2u);
    CHECK(editor_apply_brush(&editor, &map, EDITOR_BRUSH_ERASER, TILE_LAYER_GROUND,
                             end, end, &solid, NULL, &changed) == ENGINE_STATUS_OK);
    CHECK(changed == 1u && tilemap_get_const(&map, TILE_LAYER_GROUND, 5, 6)->id == 0u);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(tilemap_get_const(&map, TILE_LAYER_GROUND, 5, 6)->id == 2u);
    start.x = 0;
    start.y = 0;
    CHECK(editor_apply_brush(&editor, &map, EDITOR_BRUSH_ERASER, TILE_LAYER_GROUND,
                             start, start, &solid, NULL, &changed) == ENGINE_STATUS_OK);
    CHECK(changed == 1u && tilemap_get_const(&map, TILE_LAYER_GROUND, 0, 0)->id == 0u);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(editor_pick_tile(&map, TILE_LAYER_GROUND, start, &picked) == ENGINE_STATUS_OK);
    CHECK(picked.id == 1u && picked.mask == TILE_MASK_SOLID);
    memset(&prefab, 0, sizeof(prefab));
    prefab.layers[TILE_LAYER_GROUND] = solid;
    prefab.layers[TILE_LAYER_TRIGGERS] = make_tile(9u, TILE_MASK_HAZARD);
    start.x = 7;
    start.y = 7;
    CHECK(editor_apply_brush(&editor, &map, EDITOR_BRUSH_PREFAB, TILE_LAYER_GROUND,
                             start, start, &solid, &prefab, &changed) == ENGINE_STATUS_OK);
    CHECK(changed == 2u);
    CHECK(tilemap_get_const(&map, TILE_LAYER_TRIGGERS, 7, 7)->id == 9u);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(tilemap_get_const(&map, TILE_LAYER_TRIGGERS, 7, 7)->id == 0u);
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK);
    CHECK(editor_map_write_json(&map, first, 65536u) == ENGINE_STATUS_OK);
    CHECK(editor_map_write_json(&map, second, 65536u) == ENGINE_STATUS_OK);
    CHECK(strcmp(first, second) == 0);
    CHECK(strstr(first, "\"collision_navigation\"") != NULL);
    CHECK(strstr(first, "\"schema_version\":1") != NULL);
    CHECK(editor_map_load_json(&loaded, &loaded_arena, first, strlen(first)) == ENGINE_STATUS_OK);
    CHECK(loaded.width == map.width && loaded.height == map.height);
    CHECK(tilemap_get_const(&loaded, TILE_LAYER_TRIGGERS, 7, 7)->id == 9u);
    CHECK(tilemap_get_const(&loaded, TILE_LAYER_GROUND, 0, 0)->mask == TILE_MASK_SOLID);
    CHECK(editor_save_map(&map, "test_editor_map.json") == ENGINE_STATUS_OK);
    CHECK(remove("test_editor_map.json") == 0);
    first[10] = '!';
    CHECK(editor_map_load_json(&loaded, &loaded_arena, first, strlen(first)) ==
          ENGINE_STATUS_VALIDATION_ERROR);
    arena_free(&loaded_arena);
    arena_free(&arena);
    return 0;
}

static int test_dynamic_inspector(void)
{
    Arena arena;
    Ecs ecs;
    EditorState editor;
    EditorInspector inspector;
    TestComponent defaults;
    TestComponent *component;
    EditorFieldValue value;
    Entity first;
    Entity second;
    Entity third;
    Entity fourth;
    uint32_t cursor;
    Entity dense_before[4];
    uint32_t dense_before_count;
    CHECK(arena_init(&arena, 1024u * 1024u) == ENGINE_STATUS_OK);
    CHECK(ecs_init(&ecs, &arena, 8u, 2u) == ENGINE_STATUS_OK);
    CHECK(ecs_register_component(&ecs, TEST_COMPONENT, sizeof(TestComponent),
                                 _Alignof(TestComponent)) == ENGINE_STATUS_OK);
    CHECK(editor_init(&editor, &arena, 40u, NULL, 0u) == ENGINE_STATUS_OK);
    CHECK(editor_inspector_init(&inspector, &arena, &ecs, 2u) == ENGINE_STATUS_OK);
    memset(&defaults, 0, sizeof(defaults));
    defaults.health = 50;
    defaults.speed = 4.0f;
    defaults.active = true;
    defaults.tint.r = 255u;
    defaults.tint.a = 255u;
    memcpy(defaults.name, "entity", 7u);
    CHECK(editor_inspector_register(&inspector, TEST_COMPONENT, &TEST_DESCRIPTOR, &defaults) ==
          ENGINE_STATUS_OK);
    first = ecs_create_entity(&ecs);
    second = ecs_create_entity(&ecs);
    third = ecs_create_entity(&ecs);
    fourth = ecs_create_entity(&ecs);
    CHECK(first != 0u && second != 0u && third != 0u && fourth != 0u);
    CHECK(ecs_add_component(&ecs, first, TEST_COMPONENT, &defaults) == ENGINE_STATUS_OK);
    defaults.health = 60;
    CHECK(ecs_add_component(&ecs, second, TEST_COMPONENT, &defaults) == ENGINE_STATUS_OK);
    defaults.health = 70;
    CHECK(ecs_add_component(&ecs, third, TEST_COMPONENT, &defaults) == ENGINE_STATUS_OK);
    memset(&value, 0, sizeof(value));
    value.integer = 90;
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 0u, &value) ==
          ENGINE_STATUS_OK);
    component = (TestComponent *)ecs_get_component(&ecs, first, TEST_COMPONENT);
    CHECK(component->health == 90);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK && component->health == 50);
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK && component->health == 90);
    cursor = editor.commands.cursor;
    value.integer = 101;
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 0u, &value) ==
          ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(editor.commands.cursor == cursor && component->health == 90);
    value.floating = 8.5f;
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 1u, &value) ==
          ENGINE_STATUS_OK && component->speed == 8.5f);
    value.boolean = false;
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 2u, &value) ==
          ENGINE_STATUS_OK && !component->active);
    value.vector.x = 10.0f;
    value.vector.y = -20.0f;
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 3u, &value) ==
          ENGINE_STATUS_OK && component->position.y == -20.0f);
    value.color.r = 10u;
    value.color.g = 20u;
    value.color.b = 30u;
    value.color.a = 40u;
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 4u, &value) ==
          ENGINE_STATUS_OK && component->tint.b == 30u);
    value.integer = 2;
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 5u, &value) ==
          ENGINE_STATUS_OK && component->mode == 2);
    value.integer = 3;
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 5u, &value) ==
          ENGINE_STATUS_VALIDATION_ERROR);
    value.string = "player";
    CHECK(editor_inspector_edit_field(&editor, &inspector, first, TEST_COMPONENT, 6u, &value) ==
          ENGINE_STATUS_OK && strcmp(component->name, "player") == 0);
    CHECK(editor_inspector_add_component(&editor, &inspector, fourth, TEST_COMPONENT) ==
          ENGINE_STATUS_OK);
    CHECK(ecs_has_component(&ecs, fourth, TEST_COMPONENT));
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(!ecs_has_component(&ecs, fourth, TEST_COMPONENT));
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK);
    CHECK(editor_inspector_remove_component(&editor, &inspector, second, TEST_COMPONENT) ==
          ENGINE_STATUS_OK);
    CHECK(!ecs_has_component(&ecs, second, TEST_COMPONENT));
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    component = (TestComponent *)ecs_get_component(&ecs, second, TEST_COMPONENT);
    CHECK(component != NULL && component->health == 60);
    dense_before_count = ecs.pools[0].dense_count;
    CHECK(dense_before_count == 4u);
    memcpy(dense_before, ecs.pools[0].dense_entities, sizeof(dense_before));
    editor_select_entity(&editor, first);
    CHECK(editor_inspector_delete_entity(&editor, &inspector, first) == ENGINE_STATUS_OK);
    CHECK(!ecs_entity_alive(&ecs, first) && editor.selection.type == EDITOR_SELECTION_NONE);
    CHECK(editor_undo(&editor) == ENGINE_STATUS_OK);
    CHECK(ecs_entity_alive(&ecs, first) && editor.selection.entity == first);
    CHECK(ecs.pools[0].dense_count == dense_before_count);
    {
        uint32_t dense_index;
        for (dense_index = 0u; dense_index < dense_before_count; ++dense_index) {
            CHECK(ecs.pools[0].dense_entities[dense_index] == dense_before[dense_index]);
        }
    }
    component = (TestComponent *)ecs_get_component(&ecs, first, TEST_COMPONENT);
    CHECK(component != NULL && component->health == 90 && strcmp(component->name, "player") == 0);
    CHECK(editor_redo(&editor) == ENGINE_STATUS_OK && !ecs_entity_alive(&ecs, first));
    arena_free(&arena);
    return 0;
}

int main(void)
{
    CHECK(test_brushes_and_map_json() == 0);
    CHECK(test_dynamic_inspector() == 0);
    puts("editor map and inspector headless tests passed");
    return 0;
}
