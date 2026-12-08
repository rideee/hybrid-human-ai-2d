/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor_tool.h"

#include <string.h>

EngineStatus ENGINE_CALL editor_tool_registry_init(EditorToolRegistry *registry,
                                                  Arena *arena,
                                                  uint32_t capacity,
                                                  const EditorToolContext *context)
{
    if (registry == NULL || arena == NULL || capacity == 0u || context == NULL ||
        context->editor == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(registry, 0, sizeof(*registry));
    registry->tools = (EditorTool *)arena_alloc(arena, (size_t)capacity * sizeof(*registry->tools),
                                                _Alignof(EditorTool));
    if (registry->tools == NULL) return ENGINE_STATUS_OUT_OF_MEMORY;
    registry->arena = arena;
    registry->capacity = capacity;
    registry->context = *context;
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL editor_tool_register(EditorToolRegistry *registry,
                                             const EditorTool *tool)
{
    uint32_t index;
    EngineStatus status;
    if (registry == NULL || tool == NULL || tool->name == NULL || tool->name[0] == '\0' ||
        tool->on_init == NULL || tool->on_gui == NULL || tool->on_shutdown == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    for (index = 0u; index < registry->count; ++index) {
        if (strcmp(registry->tools[index].name, tool->name) == 0) {
            return ENGINE_STATUS_INVALID_ARGUMENT;
        }
    }
    if (registry->count >= registry->capacity) return ENGINE_STATUS_OUT_OF_MEMORY;
    status = tool->on_init(&registry->context, tool->user_data);
    if (status != ENGINE_STATUS_OK) return status;
    registry->tools[registry->count++] = *tool;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL editor_tool_run_gui(EditorToolRegistry *registry)
{
    uint32_t index;
    if (registry == NULL) return;
    for (index = 0u; index < registry->count; ++index) {
        registry->tools[index].on_gui(&registry->context, registry->tools[index].user_data);
    }
}

void ENGINE_CALL editor_tool_registry_shutdown(EditorToolRegistry *registry)
{
    uint32_t index;
    if (registry == NULL) return;
    index = registry->count;
    while (index > 0u) {
        EditorTool *tool;
        index -= 1u;
        tool = &registry->tools[index];
        tool->on_shutdown(&registry->context, tool->user_data);
    }
    registry->count = 0u;
}
