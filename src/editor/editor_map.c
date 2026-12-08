/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor.h"

#include "cJSON.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef struct EditorTileChange {
    TileLayer layer;
    TilePoint point;
    Tile previous;
    Tile next;
} EditorTileChange;

typedef struct EditorBrushCommand {
    Tilemap *map;
    EditorTileChange *changes;
    uint32_t count;
    TileRect refresh;
    int32_t maximum_x;
    int32_t maximum_y;
} EditorBrushCommand;

static const char *const EDITOR_LAYER_NAMES[TILE_LAYER_COUNT] = {
    "ground", "props", "collision_navigation", "triggers", "overhead"
};

static EngineStatus editor_brush_refresh(EditorBrushCommand *command)
{
    if (command->count > 0u &&
        tilemap_process_visible_chunks(command->map, command->refresh) == 0u) {
        return ENGINE_STATUS_FAILURE;
    }
    return ENGINE_STATUS_OK;
}

static EngineStatus ENGINE_CALL editor_brush_execute(void *user_data)
{
    EditorBrushCommand *command = (EditorBrushCommand *)user_data;
    uint32_t index;
    for (index = 0u; index < command->count; ++index) {
        EditorTileChange *change = &command->changes[index];
        EngineStatus status = tilemap_set(command->map, change->layer, change->point.x,
                                          change->point.y, &change->next);
        if (status != ENGINE_STATUS_OK) return status;
    }
    return editor_brush_refresh(command);
}

static EngineStatus ENGINE_CALL editor_brush_undo(void *user_data)
{
    EditorBrushCommand *command = (EditorBrushCommand *)user_data;
    uint32_t index = command->count;
    while (index > 0u) {
        EditorTileChange *change;
        EngineStatus status;
        index -= 1u;
        change = &command->changes[index];
        status = tilemap_set(command->map, change->layer, change->point.x, change->point.y,
                             &change->previous);
        if (status != ENGINE_STATUS_OK) return status;
    }
    return editor_brush_refresh(command);
}

static int editor_same_kind(const Tile *left, const Tile *right)
{
    return left->id == right->id && left->mask == right->mask;
}

static void editor_add_change(EditorBrushCommand *command,
                              TileLayer layer,
                              int32_t x,
                              int32_t y,
                              const Tile *next)
{
    const Tile *previous = tilemap_get_const(command->map, layer, x, y);
    EditorTileChange *change;
    if (previous == NULL || memcmp(previous, next, sizeof(*next)) == 0) return;
    change = &command->changes[command->count];
    change->layer = layer;
    change->point.x = x;
    change->point.y = y;
    change->previous = *previous;
    change->next = *next;
    command->count += 1u;
    if (x < command->refresh.x) command->refresh.x = x;
    if (y < command->refresh.y) command->refresh.y = y;
    if (x > command->maximum_x) command->maximum_x = x;
    if (y > command->maximum_y) command->maximum_y = y;
}

static EngineStatus editor_brush_allocate(EditorState *editor,
                                          Tilemap *map,
                                          uint32_t capacity,
                                          EditorBrushCommand **command,
                                          TilePoint **queue,
                                          uint8_t **visited)
{
    size_t tile_count = (size_t)map->width * map->height;
    EditorBrushCommand *payload;
    payload = (EditorBrushCommand *)arena_alloc(editor->commands.arena, sizeof(*payload),
                                                _Alignof(EditorBrushCommand));
    if (payload == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    memset(payload, 0, sizeof(*payload));
    payload->map = map;
    payload->refresh.x = INT32_MAX;
    payload->refresh.y = INT32_MAX;
    payload->maximum_x = INT32_MIN;
    payload->maximum_y = INT32_MIN;
    payload->changes = (EditorTileChange *)arena_alloc(
        editor->commands.arena, (size_t)capacity * sizeof(*payload->changes),
        _Alignof(EditorTileChange));
    if (payload->changes == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    *command = payload;
    if (queue != NULL) {
        *queue = (TilePoint *)arena_alloc(editor->commands.arena,
                                         tile_count * sizeof(**queue), _Alignof(TilePoint));
        if (*queue == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    if (visited != NULL) {
        *visited = (uint8_t *)arena_alloc(editor->commands.arena, tile_count,
                                         _Alignof(uint8_t));
        if (*visited == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
        memset(*visited, 0, tile_count);
    }
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_apply_brush(EditorState *editor,
                                           Tilemap *map,
                                           EditorBrushType brush,
                                           TileLayer layer,
                                           TilePoint start,
                                           TilePoint end,
                                           const Tile *tile,
                                           const EditorPrefab *prefab,
                                           uint32_t *changed_tiles)
{
    EditorBrushCommand *payload;
    TilePoint *queue = NULL;
    uint8_t *visited = NULL;
    EditorCommand command;
    EngineStatus status;
    Tile empty_tile;
    Tile replacement;
    uint32_t capacity;
    int32_t minimum_x = 0;
    int32_t minimum_y = 0;
    int32_t maximum_x = 0;
    int32_t maximum_y = 0;
    int32_t x;
    int32_t y;

    if (changed_tiles != NULL) *changed_tiles = 0u;
    if (editor == NULL || map == NULL || tile == NULL || layer < 0 ||
        layer >= TILE_LAYER_COUNT || brush < EDITOR_BRUSH_SINGLE ||
        brush > EDITOR_BRUSH_PREFAB || !tilemap_in_bounds(map, start.x, start.y)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (editor->mode != EDITOR_MODE_EDIT) return ENGINE_STATUS_INVALID_STATE;
    if (brush == EDITOR_BRUSH_PREFAB && prefab == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    if (brush == EDITOR_BRUSH_RECTANGLE && !tilemap_in_bounds(map, end.x, end.y)) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(&empty_tile, 0, sizeof(empty_tile));
    replacement = brush == EDITOR_BRUSH_ERASER ? empty_tile : *tile;
    if (brush == EDITOR_BRUSH_PREFAB) {
        capacity = TILE_LAYER_COUNT;
    } else if (brush == EDITOR_BRUSH_RECTANGLE) {
        minimum_x = start.x < end.x ? start.x : end.x;
        minimum_y = start.y < end.y ? start.y : end.y;
        maximum_x = start.x > end.x ? start.x : end.x;
        maximum_y = start.y > end.y ? start.y : end.y;
        capacity = (uint32_t)(maximum_x - minimum_x + 1) *
                   (uint32_t)(maximum_y - minimum_y + 1);
    } else if (brush == EDITOR_BRUSH_FLOOD_FILL) {
        if (map->width > UINT32_MAX / map->height) return ENGINE_STATUS_INVALID_ARGUMENT;
        capacity = map->width * map->height;
    } else {
        capacity = 1u;
    }
    if (brush == EDITOR_BRUSH_FLOOD_FILL) {
        status = editor_brush_allocate(editor, map, capacity, &payload, &queue, &visited);
    } else {
        status = editor_brush_allocate(editor, map, capacity, &payload, NULL, NULL);
    }
    if (status != ENGINE_STATUS_OK) return status;
    if (brush == EDITOR_BRUSH_FLOOD_FILL) {
        const Tile *origin = tilemap_get_const(map, layer, start.x, start.y);
        uint32_t head = 0u;
        uint32_t tail = 0u;
        static const int32_t offsets[4][2] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}};
        if (editor_same_kind(origin, &replacement)) return ENGINE_STATUS_OK;
        queue[tail++] = start;
        visited[(size_t)start.y * map->width + (uint32_t)start.x] = 1u;
        while (head < tail) {
            TilePoint point = queue[head++];
            uint32_t direction;
            editor_add_change(payload, layer, point.x, point.y, &replacement);
            for (direction = 0u; direction < 4u; ++direction) {
                int32_t next_x = point.x + offsets[direction][0];
                int32_t next_y = point.y + offsets[direction][1];
                size_t visited_index;
                const Tile *candidate;
                if (!tilemap_in_bounds(map, next_x, next_y)) continue;
                visited_index = (size_t)next_y * map->width + (uint32_t)next_x;
                candidate = tilemap_get_const(map, layer, next_x, next_y);
                if (visited[visited_index] == 0u && editor_same_kind(origin, candidate)) {
                    TilePoint next = {next_x, next_y};
                    visited[visited_index] = 1u;
                    queue[tail++] = next;
                }
            }
        }
    } else {
        if (brush == EDITOR_BRUSH_PREFAB) {
            for (x = 0; x < TILE_LAYER_COUNT; ++x) {
                editor_add_change(payload, (TileLayer)x, start.x, start.y, &prefab->layers[x]);
            }
        } else if (brush == EDITOR_BRUSH_RECTANGLE) {
            for (y = minimum_y; y <= maximum_y; ++y) {
                for (x = minimum_x; x <= maximum_x; ++x) {
                    editor_add_change(payload, layer, x, y, &replacement);
                }
            }
        } else {
            editor_add_change(payload, layer, start.x, start.y, &replacement);
        }
    }
    if (payload->count == 0u) return ENGINE_STATUS_OK;
    payload->refresh.width = payload->maximum_x - payload->refresh.x + 3;
    payload->refresh.height = payload->maximum_y - payload->refresh.y + 3;
    payload->refresh.x -= 1;
    payload->refresh.y -= 1;
    command.execute = editor_brush_execute;
    command.undo = editor_brush_undo;
    command.user_data = payload;
    status = editor_command_execute(&editor->commands, &command);
    if (status == ENGINE_STATUS_OK && changed_tiles != NULL) *changed_tiles = payload->count;
    return status;
}

EngineStatus ENGINE_CALL editor_pick_tile(const Tilemap *map,
                                         TileLayer layer,
                                         TilePoint point,
                                         Tile *output)
{
    const Tile *tile;
    if (map == NULL || output == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    tile = tilemap_get_const(map, layer, point.x, point.y);
    if (tile == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    *output = *tile;
    return ENGINE_STATUS_OK;
}

static cJSON *editor_tile_to_json(const Tile *tile)
{
    cJSON *object = cJSON_CreateObject();
    if (object == NULL || cJSON_AddNumberToObject(object, "id", tile->id) == NULL ||
        cJSON_AddNumberToObject(object, "mask", tile->mask) == NULL) {
        cJSON_Delete(object);
        return NULL;
    }
    return object;
}

EngineStatus ENGINE_CALL editor_map_write_json(const Tilemap *map,
                                              char *output,
                                              size_t output_capacity)
{
    cJSON *root;
    cJSON *layers;
    char *printed;
    size_t length;
    TileLayer layer;
    if (map == NULL || output == NULL || output_capacity == 0u || map->tiles == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    root = cJSON_CreateObject();
    layers = cJSON_CreateArray();
    if (root == NULL || layers == NULL ||
        cJSON_AddNumberToObject(root, "chunk_size", map->chunk_size) == NULL ||
        cJSON_AddNumberToObject(root, "height", map->height) == NULL) {
        cJSON_Delete(root);
        cJSON_Delete(layers);
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    cJSON_AddItemToObject(root, "layers", layers);
    if (cJSON_AddNumberToObject(root, "schema_version", 1.0) == NULL ||
        cJSON_AddNumberToObject(root, "width", map->width) == NULL) {
        cJSON_Delete(root);
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    for (layer = TILE_LAYER_GROUND; layer < TILE_LAYER_COUNT; ++layer) {
        cJSON *layer_object = cJSON_CreateObject();
        cJSON *tiles = cJSON_CreateArray();
        uint32_t x;
        uint32_t y;
        if (layer_object == NULL || tiles == NULL ||
            cJSON_AddStringToObject(layer_object, "name", EDITOR_LAYER_NAMES[layer]) == NULL) {
            cJSON_Delete(layer_object);
            cJSON_Delete(tiles);
            cJSON_Delete(root);
            return ENGINE_STATUS_OUT_OF_MEMORY;
        }
        cJSON_AddItemToObject(layer_object, "tiles", tiles);
        cJSON_AddItemToArray(layers, layer_object);
        for (y = 0u; y < map->height; ++y) {
            for (x = 0u; x < map->width; ++x) {
                cJSON *entry = editor_tile_to_json(tilemap_get_const(map, layer, (int32_t)x,
                                                                     (int32_t)y));
                if (entry == NULL) {
                    cJSON_Delete(root);
                    return ENGINE_STATUS_OUT_OF_MEMORY;
                }
                cJSON_AddItemToArray(tiles, entry);
            }
        }
    }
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

static int editor_json_uint(const cJSON *object, const char *name, uint32_t *value)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);
    if (!cJSON_IsNumber(item) || item->valuedouble < 0.0 ||
        item->valuedouble > UINT32_MAX ||
        item->valuedouble != (double)(uint32_t)item->valuedouble) {
        return 0;
    }
    *value = (uint32_t)item->valuedouble;
    return 1;
}

EngineStatus ENGINE_CALL editor_map_load_json(Tilemap *map,
                                             Arena *arena,
                                             const char *json,
                                             size_t length)
{
    cJSON *root;
    const cJSON *layers;
    uint32_t width;
    uint32_t height;
    uint32_t chunk_size;
    uint32_t schema_version;
    uint32_t expected;
    EngineStatus status;
    TileLayer layer;
    if (map == NULL || arena == NULL || json == NULL || length == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    root = cJSON_ParseWithLength(json, length);
    if (!cJSON_IsObject(root) || !editor_json_uint(root, "width", &width) ||
        !editor_json_uint(root, "height", &height) ||
        !editor_json_uint(root, "chunk_size", &chunk_size) ||
        !editor_json_uint(root, "schema_version", &schema_version) || schema_version != 1u ||
        width == 0u || height == 0u || width > UINT32_MAX / height) {
        cJSON_Delete(root);
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    expected = width * height;
    layers = cJSON_GetObjectItemCaseSensitive(root, "layers");
    if (!cJSON_IsArray(layers) || cJSON_GetArraySize(layers) != TILE_LAYER_COUNT ||
        expected > (uint32_t)INT_MAX) {
        cJSON_Delete(root);
        return ENGINE_STATUS_VALIDATION_ERROR;
    }
    status = tilemap_init(map, arena, width, height, chunk_size);
    if (status != ENGINE_STATUS_OK) {
        cJSON_Delete(root);
        return status;
    }
    for (layer = TILE_LAYER_GROUND; layer < TILE_LAYER_COUNT; ++layer) {
        const cJSON *layer_object = cJSON_GetArrayItem(layers, (int)layer);
        const cJSON *name = cJSON_GetObjectItemCaseSensitive(layer_object, "name");
        const cJSON *tiles = cJSON_GetObjectItemCaseSensitive(layer_object, "tiles");
        uint32_t index;
        if (!cJSON_IsString(name) || strcmp(name->valuestring, EDITOR_LAYER_NAMES[layer]) != 0 ||
            !cJSON_IsArray(tiles) || cJSON_GetArraySize(tiles) != (int)expected) {
            cJSON_Delete(root);
            return ENGINE_STATUS_VALIDATION_ERROR;
        }
        for (index = 0u; index < expected; ++index) {
            const cJSON *entry = cJSON_GetArrayItem(tiles, (int)index);
            Tile tile;
            memset(&tile, 0, sizeof(tile));
            if (!cJSON_IsObject(entry) || !editor_json_uint(entry, "id", &tile.id)) {
                cJSON_Delete(root);
                return ENGINE_STATUS_VALIDATION_ERROR;
            }
            {
                uint32_t mask;
                if (!editor_json_uint(entry, "mask", &mask) || mask > UINT16_MAX) {
                    cJSON_Delete(root);
                    return ENGINE_STATUS_VALIDATION_ERROR;
                }
                tile.mask = (uint16_t)mask;
            }
            map->tiles[((size_t)layer * height + index / width) * width + index % width] = tile;
        }
    }
    cJSON_Delete(root);
    {
        TileRect all = {0, 0, (int32_t)width, (int32_t)height};
        (void)tilemap_process_visible_chunks(map, all);
    }
    return ENGINE_STATUS_OK;
}

static EngineStatus editor_map_replace_file(const char *temporary, const char *path)
{
#ifdef _WIN32
    return MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)
               ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
#else
    return rename(temporary, path) == 0 ? ENGINE_STATUS_OK : ENGINE_STATUS_FAILURE;
#endif
}

EngineStatus ENGINE_CALL editor_save_map(const Tilemap *map, const char *path)
{
    cJSON *root;
    cJSON *layers;
    char *printed;
    char temporary[1024];
    size_t path_length;
    size_t length;
    FILE *file;
    EngineStatus result = ENGINE_STATUS_OK;
    TileLayer layer;
    if (map == NULL || path == NULL || path[0] == '\0' || map->tiles == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    /* Build through the same writer contract, without a fixed map-sized stack buffer. */
    root = cJSON_CreateObject();
    layers = cJSON_CreateArray();
    if (root == NULL || layers == NULL ||
        cJSON_AddNumberToObject(root, "chunk_size", map->chunk_size) == NULL ||
        cJSON_AddNumberToObject(root, "height", map->height) == NULL) {
        cJSON_Delete(root);
        cJSON_Delete(layers);
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    cJSON_AddItemToObject(root, "layers", layers);
    if (cJSON_AddNumberToObject(root, "schema_version", 1.0) == NULL ||
        cJSON_AddNumberToObject(root, "width", map->width) == NULL) {
        cJSON_Delete(root);
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    for (layer = TILE_LAYER_GROUND; layer < TILE_LAYER_COUNT; ++layer) {
        cJSON *object = cJSON_CreateObject();
        cJSON *tiles = cJSON_CreateArray();
        uint32_t x;
        uint32_t y;
        if (object == NULL || tiles == NULL ||
            cJSON_AddStringToObject(object, "name", EDITOR_LAYER_NAMES[layer]) == NULL) {
            cJSON_Delete(object);
            cJSON_Delete(tiles);
            cJSON_Delete(root);
            return ENGINE_STATUS_OUT_OF_MEMORY;
        }
        cJSON_AddItemToObject(object, "tiles", tiles);
        cJSON_AddItemToArray(layers, object);
        for (y = 0u; y < map->height; ++y) {
            for (x = 0u; x < map->width; ++x) {
                cJSON *entry = editor_tile_to_json(tilemap_get_const(
                    map, layer, (int32_t)x, (int32_t)y));
                if (entry == NULL) {
                    cJSON_Delete(root);
                    return ENGINE_STATUS_OUT_OF_MEMORY;
                }
                cJSON_AddItemToArray(tiles, entry);
            }
        }
    }
    printed = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (printed == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    path_length = strlen(path);
    if (path_length + 5u > sizeof(temporary)) {
        cJSON_free(printed);
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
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
    if (result == ENGINE_STATUS_OK) result = editor_map_replace_file(temporary, path);
    if (result != ENGINE_STATUS_OK) remove(temporary);
    return result;
}
