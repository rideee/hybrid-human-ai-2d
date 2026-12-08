/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor.h"
#include "engine/editor_nuklear.h"
#include "engine/editor_tool.h"

#define Vector2 RaylibVector2
#define Color RaylibColor
#define Rectangle RaylibRectangle
#define Camera2D RaylibCamera2D
#include "raylib.h"
#undef Vector2
#undef Color
#undef Rectangle
#undef Camera2D

#include "nuklear.h"

#include <stdio.h>
#include <string.h>

#define EDITOR_ARENA_BYTES (16u * 1024u * 1024u)
#define EDITOR_MAP_WIDTH 24
#define EDITOR_MAP_HEIGHT 16
#define EDITOR_TILE_SIZE 32
#define EDITOR_SCENE_X 280
#define EDITOR_SCENE_Y 96
#define DEMO_COMPONENT 1u

typedef struct EditorDemoScene {
    uint32_t ticks;
    int32_t player_health;
} EditorDemoScene;

typedef struct DemoComponent {
    int32_t health;
    float speed;
    bool active;
    Vector2 position;
    Color tint;
    int32_t mode;
    char name[24];
} DemoComponent;

typedef struct EditorUiState {
    int brush;
    int layer;
    Tile tile;
    int rectangle_active;
    TilePoint rectangle_start;
    int show_trigger_tool;
} EditorUiState;

typedef struct EditorDemo {
    EditorDemoScene scene;
    Ecs ecs;
    EditorInspector inspector;
    Entity player;
    Entity enemy;
    TriggerSwitchGraph triggers;
    TriggerSwitchTool trigger_tool;
    EditorToolRegistry tools;
    EventQueue trigger_events;
    WorldFlags trigger_flags;
} EditorDemo;

static const char *const DEMO_MODES[] = {"Idle", "Patrol", "Chase"};
static const FieldDescriptor DEMO_FIELDS[] = {
    {"health", FIELD_TYPE_INT, offsetof(DemoComponent, health), sizeof(int32_t), 0.0, 100.0, NULL, 0u},
    {"speed", FIELD_TYPE_FLOAT, offsetof(DemoComponent, speed), sizeof(float), 0.0, 20.0, NULL, 0u},
    {"active", FIELD_TYPE_BOOL, offsetof(DemoComponent, active), sizeof(bool), 0.0, 1.0, NULL, 0u},
    {"position", FIELD_TYPE_VEC2, offsetof(DemoComponent, position), sizeof(Vector2), -1000.0, 1000.0, NULL, 0u},
    {"tint", FIELD_TYPE_COLOR, offsetof(DemoComponent, tint), sizeof(Color), 0.0, 255.0, NULL, 0u},
    {"mode", FIELD_TYPE_ENUM, offsetof(DemoComponent, mode), sizeof(int32_t), 0.0, 2.0, DEMO_MODES, 3u},
    {"name", FIELD_TYPE_STRING, offsetof(DemoComponent, name), sizeof(((DemoComponent *)0)->name), 0.0, 0.0, NULL, 0u}
};
static const StructDescriptor DEMO_DESCRIPTOR = {
    "DemoComponent", sizeof(DemoComponent), ENGINE_ARRAY_COUNT(DEMO_FIELDS), DEMO_FIELDS
};

static void ENGINE_CALL demo_tick(void *user_data)
{
    EditorDemo *demo = (EditorDemo *)user_data;
    demo->scene.ticks += 1u;
    while (event_consume(&demo->trigger_events) != NULL) {
    }
}

static void overlay_checkbox(struct nk_context *ctx, const char *label,
                             EditorState *editor, EditorOverlay overlay)
{
    nk_bool enabled = (editor->overlays & (uint32_t)overlay) != 0u ? nk_true : nk_false;
    nk_checkbox_label(ctx, label, &enabled);
    editor_set_overlay(editor, overlay, enabled == nk_true);
}

static Tile make_tile(int id)
{
    Tile tile;
    memset(&tile, 0, sizeof(tile));
    tile.id = (uint32_t)id;
    tile.mask = id == 1 ? TILE_MASK_SOLID : id == 2 ? TILE_MASK_WATER : 0u;
    return tile;
}

static void editor_toolbar(struct nk_context *ctx, EditorState *editor,
                           EditorDemo *demo, Tilemap *map, EditorUiState *ui)
{
    if (nk_begin(ctx, "Toolbar", nk_rect(0.0f, 0.0f, 1280.0f, 96.0f),
                 NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 28.0f, 10);
        if (nk_button_label(ctx, "EDIT")) (void)editor_return_to_edit(editor);
        if (nk_button_label(ctx, "PLAY")) {
            if (editor->mode == EDITOR_MODE_PAUSE) (void)editor_resume(editor);
            else (void)editor_enter_play(editor);
        }
        if (nk_button_label(ctx, "PAUSE")) (void)editor_pause(editor);
        if (nk_button_label(ctx, "STEP")) (void)editor_step_frame(editor, demo_tick, demo);
        if (nk_button_label(ctx, "Undo")) (void)editor_undo(editor);
        if (nk_button_label(ctx, "Redo")) (void)editor_redo(editor);
        if (nk_button_label(ctx, "Save all")) {
            (void)editor_save_project(editor, "editor_project.json");
            (void)editor_save_map(map, "map.json");
        }
        if (nk_button_label(ctx, "Empty")) ui->tile = make_tile(0);
        if (nk_button_label(ctx, "Ground")) ui->tile = make_tile(1);
        if (nk_button_label(ctx, "Water")) ui->tile = make_tile(2);
        nk_layout_row_dynamic(ctx, 28.0f, 9);
        if (nk_button_label(ctx, "Single")) ui->brush = EDITOR_BRUSH_SINGLE;
        if (nk_button_label(ctx, "Rectangle")) {
            ui->brush = EDITOR_BRUSH_RECTANGLE;
            ui->rectangle_active = 0;
        }
        if (nk_button_label(ctx, "Flood")) ui->brush = EDITOR_BRUSH_FLOOD_FILL;
        if (nk_button_label(ctx, "Eraser")) ui->brush = EDITOR_BRUSH_ERASER;
        if (nk_button_label(ctx, "Pipette")) ui->brush = 5;
        if (nk_button_label(ctx, "Prefab")) ui->brush = EDITOR_BRUSH_PREFAB;
        if (nk_button_label(ctx, "Trigger links")) ui->show_trigger_tool = !ui->show_trigger_tool;
        nk_layout_row_dynamic(ctx, 20.0f, 1);
        ui->layer = nk_combo(ctx, (const char *const[]){"Ground", "Props", "Collision/Nav",
                             "Triggers", "Overhead"}, TILE_LAYER_COUNT, ui->layer, 18,
                             nk_vec2(180.0f, 130.0f));
    }
    nk_end(ctx);
}

static void inspector_field(struct nk_context *ctx, EditorState *editor,
                            const EditorInspector *inspector, Entity entity,
                            uint32_t component_id, const FieldDescriptor *field,
                            size_t field_index, unsigned char *component)
{
    EditorFieldValue value;
    memset(&value, 0, sizeof(value));
    nk_layout_row_dynamic(ctx, 22.0f, 2);
    nk_label(ctx, field->name, NK_TEXT_LEFT);
    if (field->type == FIELD_TYPE_INT || field->type == FIELD_TYPE_ENUM) {
        int current = *(const int32_t *)(component + field->offset);
        int edited = current;
        if (field->type == FIELD_TYPE_ENUM && field->enum_count > 0u) {
            edited = nk_combo(ctx, field->enum_names, (int)field->enum_count, current, 18,
                              nk_vec2(130.0f, 150.0f));
        } else {
            nk_property_int(ctx, "#", (int)field->min_val, &edited, (int)field->max_val, 1, 1.0f);
        }
        value.integer = edited;
        if (edited != current) {
            (void)editor_inspector_edit_field(editor, inspector, entity, component_id,
                                              field_index, &value);
        }
    } else if (field->type == FIELD_TYPE_FLOAT) {
        float current = *(const float *)(component + field->offset);
        float edited = current;
        nk_property_float(ctx, "#", (float)field->min_val, &edited, (float)field->max_val,
                          0.1f, 0.1f);
        value.floating = edited;
        if (edited != current) {
            (void)editor_inspector_edit_field(editor, inspector, entity, component_id,
                                              field_index, &value);
        }
    } else if (field->type == FIELD_TYPE_BOOL) {
        nk_bool current = *(const bool *)(component + field->offset) ? nk_true : nk_false;
        nk_bool edited = current;
        nk_checkbox_label(ctx, "#", &edited);
        value.boolean = edited == nk_true;
        if (edited != current) {
            (void)editor_inspector_edit_field(editor, inspector, entity, component_id,
                                              field_index, &value);
        }
    } else if (field->type == FIELD_TYPE_VEC2) {
        Vector2 edited = *(const Vector2 *)(component + field->offset);
        Vector2 current = edited;
        nk_property_float(ctx, "#x", (float)field->min_val, &edited.x,
                          (float)field->max_val, 0.1f, 0.1f);
        nk_layout_row_dynamic(ctx, 22.0f, 2);
        nk_label(ctx, "", NK_TEXT_LEFT);
        nk_property_float(ctx, "#y", (float)field->min_val, &edited.y,
                          (float)field->max_val, 0.1f, 0.1f);
        value.vector = edited;
        if (edited.x != current.x || edited.y != current.y) {
            (void)editor_inspector_edit_field(editor, inspector, entity, component_id,
                                              field_index, &value);
        }
    } else if (field->type == FIELD_TYPE_COLOR) {
        Color current = *(const Color *)(component + field->offset);
        int channels[4] = {current.r, current.g, current.b, current.a};
        int index;
        for (index = 0; index < 4; ++index) {
            static const char *const names[] = {"r", "g", "b", "a"};
            if (index > 0) {
                nk_layout_row_dynamic(ctx, 22.0f, 2);
                nk_label(ctx, "", NK_TEXT_LEFT);
            }
            nk_property_int(ctx, names[index], 0, &channels[index], 255, 1, 1.0f);
        }
        value.color.r = (uint8_t)channels[0];
        value.color.g = (uint8_t)channels[1];
        value.color.b = (uint8_t)channels[2];
        value.color.a = (uint8_t)channels[3];
        if (channels[0] != current.r || channels[1] != current.g ||
            channels[2] != current.b || channels[3] != current.a) {
            (void)editor_inspector_edit_field(editor, inspector, entity, component_id,
                                              field_index, &value);
        }
    } else if (field->type == FIELD_TYPE_STRING) {
        char *text = (char *)(component + field->offset);
        char edited[64];
        nk_flags event;
        snprintf(edited, sizeof(edited), "%s", text);
        event = nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, edited, sizeof(edited),
                                               nk_filter_default);
        value.string = edited;
        if ((event & NK_EDIT_COMMITED) != 0u && strcmp(edited, text) != 0) {
            (void)editor_inspector_edit_field(editor, inspector, entity, component_id,
                                              field_index, &value);
        }
    }
}

static void editor_inspector(struct nk_context *ctx, EditorState *editor,
                             EditorDemo *demo, Tilemap *map)
{
    char text[128];
    if (nk_begin(ctx, "Inspector", nk_rect(0.0f, 96.0f, 280.0f, 624.0f),
                 NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
        uint32_t binding_index;
        nk_layout_row_dynamic(ctx, 22.0f, 1);
        snprintf(text, sizeof(text), "Mode: %s", editor->mode == EDITOR_MODE_EDIT ? "EDIT" :
                 editor->mode == EDITOR_MODE_PLAY ? "PLAY" : "PAUSE");
        nk_label(ctx, text, NK_TEXT_LEFT);
        snprintf(text, sizeof(text), "Simulation ticks: %u", demo->scene.ticks);
        nk_label(ctx, text, NK_TEXT_LEFT);
        if (nk_button_label(ctx, "Select player")) editor_select_entity(editor, demo->player);
        if (nk_button_label(ctx, "Select enemy")) editor_select_entity(editor, demo->enemy);
        if (nk_button_label(ctx, "Clear selection")) editor_clear_selection(editor);
        if (editor->selection.type == EDITOR_SELECTION_ENTITY) {
            Entity entity = editor->selection.entity;
            snprintf(text, sizeof(text), "Entity: %u", entity);
            nk_label(ctx, text, NK_TEXT_LEFT);
            for (binding_index = 0u; binding_index < demo->inspector.count; ++binding_index) {
                const EditorComponentBinding *binding = &demo->inspector.bindings[binding_index];
                unsigned char *component = (unsigned char *)ecs_get_component(
                    &demo->ecs, entity, binding->component_id);
                nk_layout_row_dynamic(ctx, 24.0f, 2);
                nk_label(ctx, binding->descriptor->struct_name, NK_TEXT_LEFT);
                if (component == NULL) {
                    if (nk_button_label(ctx, "Add")) {
                        (void)editor_inspector_add_component(editor, &demo->inspector, entity,
                                                             binding->component_id);
                    }
                    continue;
                }
                if (nk_button_label(ctx, "Remove")) {
                    (void)editor_inspector_remove_component(editor, &demo->inspector, entity,
                                                            binding->component_id);
                    continue;
                }
                {
                    size_t field_index;
                    for (field_index = 0u; field_index < binding->descriptor->field_count;
                         ++field_index) {
                        inspector_field(ctx, editor, &demo->inspector, entity,
                                        binding->component_id,
                                        &binding->descriptor->fields[field_index],
                                        field_index, component);
                    }
                }
            }
            nk_layout_row_dynamic(ctx, 24.0f, 1);
            if (nk_button_label(ctx, "Delete entity")) {
                (void)editor_inspector_delete_entity(editor, &demo->inspector, entity);
            }
        } else if (editor->selection.type == EDITOR_SELECTION_TILE) {
            const Tile *tile = tilemap_get_const(map, editor->selection.layer,
                                                 editor->selection.tile.x,
                                                 editor->selection.tile.y);
            int id;
            int mask;
            snprintf(text, sizeof(text), "Tile: %d, %d / layer %d", editor->selection.tile.x,
                     editor->selection.tile.y, (int)editor->selection.layer);
            nk_layout_row_dynamic(ctx, 22.0f, 1);
            nk_label(ctx, text, NK_TEXT_LEFT);
            if (tile != NULL) {
                Tile edited;
                id = (int)tile->id;
                mask = (int)tile->mask;
                nk_layout_row_dynamic(ctx, 22.0f, 2);
                nk_label(ctx, "id", NK_TEXT_LEFT);
                nk_property_int(ctx, "#", 0, &id, 65535, 1, 1.0f);
                nk_layout_row_dynamic(ctx, 22.0f, 2);
                nk_label(ctx, "mask", NK_TEXT_LEFT);
                nk_property_int(ctx, "#", 0, &mask, 127, 1, 1.0f);
                edited = *tile;
                edited.id = (uint32_t)id;
                edited.mask = (uint16_t)mask;
                if (id != (int)tile->id || mask != (int)tile->mask) {
                    (void)editor_edit_tile(editor, map, editor->selection.layer,
                                           editor->selection.tile.x, editor->selection.tile.y,
                                           &edited);
                }
            }
        } else {
            nk_label(ctx, "Nothing selected", NK_TEXT_LEFT);
        }
        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_label(ctx, "Debug overlays", NK_TEXT_LEFT);
        overlay_checkbox(ctx, "Grid", editor, EDITOR_OVERLAY_GRID);
        overlay_checkbox(ctx, "Hitboxes", editor, EDITOR_OVERLAY_HITBOXES);
        overlay_checkbox(ctx, "AI Paths", editor, EDITOR_OVERLAY_AI_PATHS);
        overlay_checkbox(ctx, "Trigger Zones", editor, EDITOR_OVERLAY_TRIGGER_ZONES);
        overlay_checkbox(ctx, "Light Bounds", editor, EDITOR_OVERLAY_LIGHT_BOUNDS);
    }
    nk_end(ctx);
}

static void trigger_tool_panel(struct nk_context *ctx, EditorState *editor,
                               EditorDemo *demo, EditorUiState *ui)
{
    char text[128];
    uint32_t index;
    if (!ui->show_trigger_tool) return;
    if (nk_begin(ctx, "Trigger Switch Tool", nk_rect(300.0f, 116.0f, 360.0f, 360.0f),
                 NK_WINDOW_BORDER | NK_WINDOW_TITLE | NK_WINDOW_CLOSABLE)) {
        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_label(ctx, "Select source, then gate in the scene", NK_TEXT_LEFT);
        snprintf(text, sizeof(text), "Source: %u", demo->trigger_tool.selected_source);
        nk_label(ctx, text, NK_TEXT_LEFT);
        snprintf(text, sizeof(text), "Gate: %u", demo->trigger_tool.selected_gate);
        nk_label(ctx, text, NK_TEXT_LEFT);
        demo->trigger_tool.kind = nk_combo(ctx, (const char *const[]){"Lever", "Pressure plate"},
                                          2, demo->trigger_tool.kind, 20,
                                          nk_vec2(180.0f, 80.0f));
        {
            int flag = (int)demo->trigger_tool.flag_index;
            nk_property_int(ctx, "World flag", 0, &flag, 255, 1, 1.0f);
            demo->trigger_tool.flag_index = (uint32_t)flag;
        }
        {
            nk_bool inverted = demo->trigger_tool.inverted != 0 ? nk_true : nk_false;
            nk_checkbox_label(ctx, "Inverted", &inverted);
            demo->trigger_tool.inverted = inverted == nk_true;
        }
        nk_layout_row_dynamic(ctx, 26.0f, 2);
        if (nk_button_label(ctx, "Link") && demo->trigger_tool.selected_source != 0u &&
            demo->trigger_tool.selected_gate != 0u) {
            TriggerSwitchRelation relation;
            memset(&relation, 0, sizeof(relation));
            relation.source = demo->trigger_tool.selected_source;
            relation.gate = demo->trigger_tool.selected_gate;
            relation.flag_index = demo->trigger_tool.flag_index;
            relation.kind = demo->trigger_tool.kind;
            relation.inverted = demo->trigger_tool.inverted;
            (void)trigger_switch_add(editor, &demo->triggers, &relation, NULL);
        }
        if (nk_button_label(ctx, "Save JSON")) {
            (void)trigger_switch_save(&demo->triggers, "trigger_switches.json");
        }
        if (editor->mode != EDITOR_MODE_EDIT && demo->trigger_tool.selected_source != 0u &&
            nk_button_label(ctx, "Pulse source in PLAY")) {
            uint32_t type = demo->trigger_tool.kind == TRIGGER_SWITCH_PRESSURE_PLATE
                                ? ENGINE_EVENT_TRIGGER : ENGINE_EVENT_INTERACTION;
            (void)event_publish(&demo->trigger_events, type, demo->scene.ticks,
                                demo->trigger_tool.selected_source, 0u, 1, 0u);
            (void)trigger_switch_update(&demo->triggers, &demo->trigger_events,
                                        &demo->trigger_flags);
        }
        nk_layout_row_dynamic(ctx, 22.0f, 1);
        for (index = 0u; index < demo->triggers.count; ++index) {
            TriggerSwitchRelation *relation = &demo->triggers.relations[index];
            snprintf(text, sizeof(text), "#%u  %u -> %u  flag %u%s", relation->id,
                     relation->source, relation->gate, relation->flag_index,
                     relation->inverted ? " inverted" : "");
            nk_label(ctx, text, NK_TEXT_LEFT);
            snprintf(text, sizeof(text), "Remove #%u", relation->id);
            if (nk_button_label(ctx, text)) {
                (void)trigger_switch_remove(editor, &demo->triggers, relation->id);
                break;
            }
        }
    }
    nk_end(ctx);
}

static RaylibColor tile_color(uint32_t id, TileLayer layer)
{
    if (layer == TILE_LAYER_TRIGGERS && id != 0u) return (RaylibColor){80, 220, 160, 150};
    if (id == 1u) return (RaylibColor){68, 110, 72, 255};
    if (id == 2u) return (RaylibColor){45, 85, 140, 255};
    if (id != 0u && layer != TILE_LAYER_GROUND) return (RaylibColor){150, 100, 170, 180};
    return (RaylibColor){38, 44, 52, 255};
}

static void draw_scene(const EditorState *editor, const Tilemap *map, const EditorUiState *ui)
{
    int32_t x;
    int32_t y;
    DrawRectangle(EDITOR_SCENE_X, EDITOR_SCENE_Y, 1000, 624, (RaylibColor){18, 22, 28, 255});
    for (y = 0; y < (int32_t)map->height; ++y) {
        for (x = 0; x < (int32_t)map->width; ++x) {
            const Tile *ground = tilemap_get_const(map, TILE_LAYER_GROUND, x, y);
            const Tile *active = tilemap_get_const(map, (TileLayer)ui->layer, x, y);
            DrawRectangle(EDITOR_SCENE_X + x * EDITOR_TILE_SIZE,
                          EDITOR_SCENE_Y + y * EDITOR_TILE_SIZE,
                          EDITOR_TILE_SIZE - 1, EDITOR_TILE_SIZE - 1, tile_color(ground->id, 0));
            if (ui->layer != TILE_LAYER_GROUND && active->id != 0u) {
                DrawRectangle(EDITOR_SCENE_X + x * EDITOR_TILE_SIZE + 5,
                              EDITOR_SCENE_Y + y * EDITOR_TILE_SIZE + 5,
                              EDITOR_TILE_SIZE - 11, EDITOR_TILE_SIZE - 11,
                              tile_color(active->id, (TileLayer)ui->layer));
            }
        }
    }
    if ((editor->overlays & EDITOR_OVERLAY_GRID) != 0u) {
        for (x = 0; x <= EDITOR_MAP_WIDTH; ++x) {
            DrawLine(EDITOR_SCENE_X + x * EDITOR_TILE_SIZE, EDITOR_SCENE_Y,
                     EDITOR_SCENE_X + x * EDITOR_TILE_SIZE,
                     EDITOR_SCENE_Y + EDITOR_MAP_HEIGHT * EDITOR_TILE_SIZE,
                     (RaylibColor){75, 82, 90, 255});
        }
        for (y = 0; y <= EDITOR_MAP_HEIGHT; ++y) {
            DrawLine(EDITOR_SCENE_X, EDITOR_SCENE_Y + y * EDITOR_TILE_SIZE,
                     EDITOR_SCENE_X + EDITOR_MAP_WIDTH * EDITOR_TILE_SIZE,
                     EDITOR_SCENE_Y + y * EDITOR_TILE_SIZE,
                     (RaylibColor){75, 82, 90, 255});
        }
    }
    DrawCircle(EDITOR_SCENE_X + 5 * EDITOR_TILE_SIZE + 16,
               EDITOR_SCENE_Y + 5 * EDITOR_TILE_SIZE + 16, 11.0f,
               (RaylibColor){230, 195, 70, 255});
    DrawCircle(EDITOR_SCENE_X + 12 * EDITOR_TILE_SIZE + 16,
               EDITOR_SCENE_Y + 8 * EDITOR_TILE_SIZE + 16, 11.0f,
               (RaylibColor){210, 80, 80, 255});
    if (editor->selection.type == EDITOR_SELECTION_TILE) {
        DrawRectangleLines(EDITOR_SCENE_X + editor->selection.tile.x * EDITOR_TILE_SIZE,
                           EDITOR_SCENE_Y + editor->selection.tile.y * EDITOR_TILE_SIZE,
                           EDITOR_TILE_SIZE, EDITOR_TILE_SIZE, (RaylibColor){255, 255, 255, 255});
    }
    if (ui->rectangle_active) {
        DrawRectangleLines(EDITOR_SCENE_X + ui->rectangle_start.x * EDITOR_TILE_SIZE,
                           EDITOR_SCENE_Y + ui->rectangle_start.y * EDITOR_TILE_SIZE,
                           EDITOR_TILE_SIZE, EDITOR_TILE_SIZE, (RaylibColor){255, 220, 80, 255});
    }
}

static void scene_input(struct nk_context *ctx, EditorState *editor, EditorDemo *demo,
                        Tilemap *map, EditorUiState *ui)
{
    int mouse_x = GetMouseX();
    int mouse_y = GetMouseY();
    int32_t x = (mouse_x - EDITOR_SCENE_X) / EDITOR_TILE_SIZE;
    int32_t y = (mouse_y - EDITOR_SCENE_Y) / EDITOR_TILE_SIZE;
    TilePoint point = {x, y};
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || nk_window_is_any_hovered(ctx) ||
        mouse_x < EDITOR_SCENE_X || mouse_y < EDITOR_SCENE_Y ||
        !tilemap_in_bounds(map, x, y)) return;
    if (x == 5 && y == 5 && ecs_entity_alive(&demo->ecs, demo->player)) {
        editor_select_entity(editor, demo->player);
        return;
    }
    if (x == 12 && y == 8 && ecs_entity_alive(&demo->ecs, demo->enemy)) {
        editor_select_entity(editor, demo->enemy);
        return;
    }
    (void)editor_select_tile(editor, (TileLayer)ui->layer, x, y);
    if (editor->mode != EDITOR_MODE_EDIT) return;
    if (ui->brush == 5) {
        (void)editor_pick_tile(map, (TileLayer)ui->layer, point, &ui->tile);
    } else if (ui->brush == EDITOR_BRUSH_RECTANGLE) {
        if (!ui->rectangle_active) {
            ui->rectangle_start = point;
            ui->rectangle_active = 1;
        } else {
            (void)editor_apply_brush(editor, map, EDITOR_BRUSH_RECTANGLE,
                                     (TileLayer)ui->layer, ui->rectangle_start, point,
                                     &ui->tile, NULL, NULL);
            ui->rectangle_active = 0;
        }
    } else if (ui->brush == EDITOR_BRUSH_PREFAB) {
        EditorPrefab prefab;
        memset(&prefab, 0, sizeof(prefab));
        prefab.layers[TILE_LAYER_GROUND] = ui->tile;
        prefab.layers[TILE_LAYER_TRIGGERS] = make_tile(ui->tile.id != 0u ? 9 : 0);
        if (prefab.layers[TILE_LAYER_TRIGGERS].id != 0u) {
            prefab.layers[TILE_LAYER_TRIGGERS].mask = TILE_MASK_HAZARD;
        }
        (void)editor_apply_brush(editor, map, EDITOR_BRUSH_PREFAB, (TileLayer)ui->layer,
                                 point, point, &ui->tile, &prefab, NULL);
    } else {
        (void)editor_apply_brush(editor, map, (EditorBrushType)ui->brush,
                                 (TileLayer)ui->layer, point, point, &ui->tile, NULL, NULL);
    }
}

static int demo_init(EditorDemo *demo, Arena *arena)
{
    DemoComponent component;
    memset(demo, 0, sizeof(*demo));
    demo->scene.player_health = 100;
    if (ecs_init(&demo->ecs, arena, 16u, 2u) != ENGINE_STATUS_OK ||
        ecs_register_component(&demo->ecs, DEMO_COMPONENT, sizeof(DemoComponent),
                               _Alignof(DemoComponent)) != ENGINE_STATUS_OK ||
        editor_inspector_init(&demo->inspector, arena, &demo->ecs, 2u) != ENGINE_STATUS_OK) {
        return 0;
    }
    memset(&component, 0, sizeof(component));
    component.health = 100;
    component.speed = 5.0f;
    component.active = true;
    component.tint.r = 230u;
    component.tint.g = 195u;
    component.tint.b = 70u;
    component.tint.a = 255u;
    memcpy(component.name, "Player", 7u);
    if (editor_inspector_register(&demo->inspector, DEMO_COMPONENT, &DEMO_DESCRIPTOR,
                                  &component) != ENGINE_STATUS_OK) return 0;
    demo->player = ecs_create_entity(&demo->ecs);
    demo->enemy = ecs_create_entity(&demo->ecs);
    if (demo->player == 0u || demo->enemy == 0u ||
        ecs_add_component(&demo->ecs, demo->player, DEMO_COMPONENT, &component) != ENGINE_STATUS_OK)
        return 0;
    component.health = 60;
    component.tint.r = 210u;
    component.tint.g = 80u;
    component.tint.b = 80u;
    component.mode = 1;
    memcpy(component.name, "Enemy", 6u);
    return ecs_add_component(&demo->ecs, demo->enemy, DEMO_COMPONENT, &component) == ENGINE_STATUS_OK;
}

static int demo_tools_init(EditorDemo *demo, EditorState *editor, Arena *arena, Tilemap *map)
{
    EditorToolContext context;
    EditorTool tool;
    memset(&context, 0, sizeof(context));
    if (trigger_switch_init(&demo->triggers, arena, 64u) != ENGINE_STATUS_OK ||
        event_queue_init(&demo->trigger_events, arena, 64u) != ENGINE_STATUS_OK) return 0;
    world_flags_clear(&demo->trigger_flags);
    demo->trigger_tool.graph = &demo->triggers;
    demo->trigger_tool.ecs = &demo->ecs;
    context.editor = editor;
    context.ecs = &demo->ecs;
    context.reflection = &demo->inspector;
    context.tilemap = map;
    if (editor_tool_registry_init(&demo->tools, arena, 8u, &context) != ENGINE_STATUS_OK) return 0;
    editor_tool_trigger_switch(&tool, &demo->trigger_tool);
    return editor_tool_register(&demo->tools, &tool) == ENGINE_STATUS_OK;
}

int main(void)
{
    Arena arena;
    EditorNuklear *backend;
    struct nk_context *ctx;
    EditorState editor;
    EditorDemo demo;
    EditorUiState ui;
    Tilemap map;
    if (arena_init(&arena, EDITOR_ARENA_BYTES) != ENGINE_STATUS_OK) return 1;
    memset(&ui, 0, sizeof(ui));
    ui.tile = make_tile(1);
    if (!demo_init(&demo, &arena) ||
        tilemap_init(&map, &arena, EDITOR_MAP_WIDTH, EDITOR_MAP_HEIGHT, 4u) != ENGINE_STATUS_OK ||
        editor_init(&editor, &arena, 256u, &demo.scene, sizeof(demo.scene)) != ENGINE_STATUS_OK ||
        !demo_tools_init(&demo, &editor, &arena, &map)) {
        arena_free(&arena);
        return 1;
    }
    backend = (EditorNuklear *)arena_alloc(&arena, editor_nuklear_size(), _Alignof(long double));
    if (backend == NULL) {
        arena_free(&arena);
        return 1;
    }
    InitWindow(1280, 720, "Hybrid Human AI 2D - Editor");
    SetTargetFPS(60);
    if (editor_nuklear_init(backend) != ENGINE_STATUS_OK) {
        CloseWindow();
        arena_free(&arena);
        return 1;
    }
    ctx = editor_nuklear_context(backend);
    while (!WindowShouldClose()) {
        if (editor.mode == EDITOR_MODE_PLAY) (void)editor_advance(&editor, demo_tick, &demo);
        editor_nuklear_input(backend);
        editor_toolbar(ctx, &editor, &demo, &map, &ui);
        editor_inspector(ctx, &editor, &demo, &map);
        editor_tool_run_gui(&demo.tools);
        trigger_tool_panel(ctx, &editor, &demo, &ui);
        scene_input(ctx, &editor, &demo, &map, &ui);
        BeginDrawing();
        ClearBackground((RaylibColor){12, 15, 20, 255});
        draw_scene(&editor, &map, &ui);
        editor_nuklear_render(backend);
        EndDrawing();
    }
    editor_nuklear_shutdown(backend);
    editor_tool_registry_shutdown(&demo.tools);
    CloseWindow();
    arena_free(&arena);
    return 0;
}
