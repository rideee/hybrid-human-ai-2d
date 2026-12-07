/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor.h"
#include "engine/editor_nuklear.h"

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

#define EDITOR_ARENA_BYTES (8u * 1024u * 1024u)
#define EDITOR_MAP_WIDTH 24
#define EDITOR_MAP_HEIGHT 16
#define EDITOR_TILE_SIZE 32

typedef struct EditorDemoScene {
    uint32_t ticks;
    int32_t player_health;
} EditorDemoScene;

static void ENGINE_CALL demo_tick(void *user_data)
{
    EditorDemoScene *scene = (EditorDemoScene *)user_data;
    scene->ticks += 1u;
}

static void overlay_checkbox(struct nk_context *ctx, const char *label,
                             EditorState *editor, EditorOverlay overlay)
{
    nk_bool enabled = (editor->overlays & (uint32_t)overlay) != 0u ? nk_true : nk_false;
    nk_checkbox_label(ctx, label, &enabled);
    editor_set_overlay(editor, overlay, enabled == nk_true);
}

static void editor_toolbar(struct nk_context *ctx, EditorState *editor, int *brush,
                           EditorDemoScene *scene)
{
    if (nk_begin(ctx, "Toolbar", nk_rect(0.0f, 0.0f, 1280.0f, 64.0f),
                 NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 34.0f, 10);
        if (nk_button_label(ctx, "EDIT")) (void)editor_return_to_edit(editor);
        if (nk_button_label(ctx, "PLAY")) {
            if (editor->mode == EDITOR_MODE_PAUSE) {
                (void)editor_resume(editor);
            } else {
                (void)editor_enter_play(editor);
            }
        }
        if (nk_button_label(ctx, "PAUSE")) (void)editor_pause(editor);
        if (nk_button_label(ctx, "STEP")) (void)editor_step_frame(editor, demo_tick, scene);
        if (nk_button_label(ctx, "Undo")) (void)editor_undo(editor);
        if (nk_button_label(ctx, "Redo")) (void)editor_redo(editor);
        if (nk_button_label(ctx, "Save")) (void)editor_save_project(editor, "editor_project.json");
        if (nk_button_label(ctx, "Empty")) *brush = 0;
        if (nk_button_label(ctx, "Ground")) *brush = 1;
        if (nk_button_label(ctx, "Water")) *brush = 2;
    }
    nk_end(ctx);
}

static void editor_inspector(struct nk_context *ctx, EditorState *editor,
                             const EditorDemoScene *scene)
{
    char text[128];
    if (nk_begin(ctx, "Inspector", nk_rect(0.0f, 64.0f, 250.0f, 656.0f),
                 NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
        nk_layout_row_dynamic(ctx, 24.0f, 1);
        snprintf(text, sizeof(text), "Mode: %s", editor->mode == EDITOR_MODE_EDIT ? "EDIT" :
                 editor->mode == EDITOR_MODE_PLAY ? "PLAY" : "PAUSE");
        nk_label(ctx, text, NK_TEXT_LEFT);
        snprintf(text, sizeof(text), "Simulation ticks: %u", scene->ticks);
        nk_label(ctx, text, NK_TEXT_LEFT);
        nk_label(ctx, "Entity selection", NK_TEXT_LEFT);
        if (nk_button_label(ctx, "Player / Entity 1")) editor_select_entity(editor, 1u);
        if (nk_button_label(ctx, "Enemy / Entity 2")) editor_select_entity(editor, 2u);
        if (nk_button_label(ctx, "Clear selection")) editor_clear_selection(editor);
        if (editor->selection.type == EDITOR_SELECTION_ENTITY) {
            snprintf(text, sizeof(text), "Selected entity: %u", editor->selection.entity);
            nk_label(ctx, text, NK_TEXT_LEFT);
        } else if (editor->selection.type == EDITOR_SELECTION_TILE) {
            snprintf(text, sizeof(text), "Tile: %d, %d / layer %d", editor->selection.tile.x,
                     editor->selection.tile.y, (int)editor->selection.layer);
            nk_label(ctx, text, NK_TEXT_LEFT);
        } else {
            nk_label(ctx, "Nothing selected", NK_TEXT_LEFT);
        }
        nk_label(ctx, "Debug overlays", NK_TEXT_LEFT);
        overlay_checkbox(ctx, "Grid", editor, EDITOR_OVERLAY_GRID);
        overlay_checkbox(ctx, "Hitboxes", editor, EDITOR_OVERLAY_HITBOXES);
        overlay_checkbox(ctx, "AI Paths", editor, EDITOR_OVERLAY_AI_PATHS);
        overlay_checkbox(ctx, "Trigger Zones", editor, EDITOR_OVERLAY_TRIGGER_ZONES);
        overlay_checkbox(ctx, "Light Bounds", editor, EDITOR_OVERLAY_LIGHT_BOUNDS);
    }
    nk_end(ctx);
}

static void draw_scene(const EditorState *editor, const Tilemap *map, int brush)
{
    int32_t x;
    int32_t y;
    (void)brush;
    DrawRectangle(250, 64, 1030, 656, (RaylibColor){18, 22, 28, 255});
    for (y = 0; y < (int32_t)map->height; ++y) {
        for (x = 0; x < (int32_t)map->width; ++x) {
            const Tile *tile = tilemap_get_const(map, TILE_LAYER_GROUND, x, y);
            RaylibColor color = tile->id == 1u ? (RaylibColor){68, 110, 72, 255} :
                                tile->id == 2u ? (RaylibColor){45, 85, 140, 255} :
                                (RaylibColor){38, 44, 52, 255};
            DrawRectangle(250 + x * EDITOR_TILE_SIZE, 64 + y * EDITOR_TILE_SIZE,
                          EDITOR_TILE_SIZE - 1, EDITOR_TILE_SIZE - 1, color);
        }
    }
    if ((editor->overlays & EDITOR_OVERLAY_GRID) != 0u) {
        for (x = 0; x <= EDITOR_MAP_WIDTH; ++x) {
            DrawLine(250 + x * EDITOR_TILE_SIZE, 64, 250 + x * EDITOR_TILE_SIZE,
                     64 + EDITOR_MAP_HEIGHT * EDITOR_TILE_SIZE, (RaylibColor){75, 82, 90, 255});
        }
        for (y = 0; y <= EDITOR_MAP_HEIGHT; ++y) {
            DrawLine(250, 64 + y * EDITOR_TILE_SIZE, 250 + EDITOR_MAP_WIDTH * EDITOR_TILE_SIZE,
                     64 + y * EDITOR_TILE_SIZE, (RaylibColor){75, 82, 90, 255});
        }
    }
    DrawCircle(250 + 5 * EDITOR_TILE_SIZE + 16, 64 + 5 * EDITOR_TILE_SIZE + 16, 11.0f,
               (RaylibColor){230, 195, 70, 255});
    DrawCircle(250 + 12 * EDITOR_TILE_SIZE + 16, 64 + 8 * EDITOR_TILE_SIZE + 16, 11.0f,
               (RaylibColor){210, 80, 80, 255});
    if ((editor->overlays & EDITOR_OVERLAY_HITBOXES) != 0u) {
        DrawRectangleLines(250 + 5 * EDITOR_TILE_SIZE + 4, 64 + 5 * EDITOR_TILE_SIZE + 4, 24, 24,
                           (RaylibColor){255, 255, 255, 255});
        DrawRectangleLines(250 + 12 * EDITOR_TILE_SIZE + 4, 64 + 8 * EDITOR_TILE_SIZE + 4, 24, 24,
                           (RaylibColor){255, 255, 255, 255});
    }
    if ((editor->overlays & EDITOR_OVERLAY_AI_PATHS) != 0u) {
        DrawLine(250 + 12 * EDITOR_TILE_SIZE + 16, 64 + 8 * EDITOR_TILE_SIZE + 16,
                 250 + 17 * EDITOR_TILE_SIZE + 16, 64 + 10 * EDITOR_TILE_SIZE + 16,
                 (RaylibColor){220, 80, 210, 255});
    }
    if ((editor->overlays & EDITOR_OVERLAY_TRIGGER_ZONES) != 0u) {
        DrawRectangleLines(250 + 2 * EDITOR_TILE_SIZE, 64 + 2 * EDITOR_TILE_SIZE, 96, 64,
                           (RaylibColor){80, 220, 160, 255});
    }
    if ((editor->overlays & EDITOR_OVERLAY_LIGHT_BOUNDS) != 0u) {
        DrawCircleLines(250 + 5 * EDITOR_TILE_SIZE + 16, 64 + 5 * EDITOR_TILE_SIZE + 16, 96.0f,
                        (RaylibColor){240, 220, 100, 255});
    }
    if (editor->selection.type == EDITOR_SELECTION_TILE) {
        DrawRectangleLines(250 + editor->selection.tile.x * EDITOR_TILE_SIZE,
                           64 + editor->selection.tile.y * EDITOR_TILE_SIZE,
                           EDITOR_TILE_SIZE, EDITOR_TILE_SIZE, (RaylibColor){255, 255, 255, 255});
    }
}

static void scene_input(struct nk_context *ctx, EditorState *editor, Tilemap *map, int brush)
{
    int mouse_x = GetMouseX();
    int mouse_y = GetMouseY();
    int32_t x = (mouse_x - 250) / EDITOR_TILE_SIZE;
    int32_t y = (mouse_y - 64) / EDITOR_TILE_SIZE;
    Tile tile;
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || nk_window_is_any_hovered(ctx) ||
        mouse_x < 250 || mouse_y < 64 || !tilemap_in_bounds(map, x, y)) {
        return;
    }
    if (x == 5 && y == 5) {
        editor_select_entity(editor, 1u);
        return;
    }
    if (x == 12 && y == 8) {
        editor_select_entity(editor, 2u);
        return;
    }
    (void)editor_select_tile(editor, TILE_LAYER_GROUND, x, y);
    if (editor->mode == EDITOR_MODE_EDIT) {
        memset(&tile, 0, sizeof(tile));
        tile.id = (uint32_t)brush;
        tile.mask = brush == 1 ? TILE_MASK_SOLID : brush == 2 ? TILE_MASK_WATER : 0u;
        (void)editor_edit_tile(editor, map, TILE_LAYER_GROUND, x, y, &tile);
    }
}

int main(void)
{
    Arena arena;
    EditorNuklear *backend;
    struct nk_context *ctx;
    EditorState editor;
    EditorDemoScene scene;
    Tilemap map;
    int brush = 1;
    if (arena_init(&arena, EDITOR_ARENA_BYTES) != ENGINE_STATUS_OK) return 1;
    scene.ticks = 0u;
    scene.player_health = 100;
    if (tilemap_init(&map, &arena, EDITOR_MAP_WIDTH, EDITOR_MAP_HEIGHT, 4u) != ENGINE_STATUS_OK ||
        editor_init(&editor, &arena, 256u, &scene, sizeof(scene)) != ENGINE_STATUS_OK) {
        arena_free(&arena);
        return 1;
    }
    backend = (EditorNuklear *)arena_alloc(&arena, editor_nuklear_size(), _Alignof(long double));
    if (backend == NULL) {
        arena_free(&arena);
        return 1;
    }
    InitWindow(1280, 720, "Hybrid Human AI 2D — Editor");
    SetTargetFPS(60);
    if (editor_nuklear_init(backend) != ENGINE_STATUS_OK) {
        CloseWindow();
        arena_free(&arena);
        return 1;
    }
    ctx = editor_nuklear_context(backend);
    while (!WindowShouldClose()) {
        if (editor.mode == EDITOR_MODE_PLAY) (void)editor_advance(&editor, demo_tick, &scene);
        editor_nuklear_input(backend);
        editor_toolbar(ctx, &editor, &brush, &scene);
        editor_inspector(ctx, &editor, &scene);
        scene_input(ctx, &editor, &map, brush);
        BeginDrawing();
        ClearBackground((RaylibColor){12, 15, 20, 255});
        draw_scene(&editor, &map, brush);
        editor_nuklear_render(backend);
        EndDrawing();
    }
    editor_nuklear_shutdown(backend);
    CloseWindow();
    arena_free(&arena);
    return 0;
}
