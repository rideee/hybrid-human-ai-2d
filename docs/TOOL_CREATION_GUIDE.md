# Editor tool creation guide

**Polski:** [TOOL_CREATION_GUIDE.pl.md](TOOL_CREATION_GUIDE.pl.md)

## Principle

A tool adds a game workflow and data without changing `engine_core`. Put GUI-independent logic in `src/editor/tools/`, public contracts in `include/engine/`, and optional Nuklear panels in the editor application. Tools receive dependencies through `EditorToolContext`; no global state is used.

## Descriptor and lifecycle

```c
static EngineStatus ENGINE_CALL tool_init(EditorToolContext *ctx, void *user_data)
{
    MyTool *tool = (MyTool *)user_data;
    if (ctx == NULL || tool == NULL || ctx->editor == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    tool->last_entity = ECS_INVALID_ENTITY;
    return ENGINE_STATUS_OK;
}

static void ENGINE_CALL tool_gui(EditorToolContext *ctx, void *user_data)
{
    MyTool *tool = (MyTool *)user_data;
    if (ctx->editor->selection.type == EDITOR_SELECTION_ENTITY) {
        tool->last_entity = ctx->editor->selection.entity;
    }
}

static void ENGINE_CALL tool_shutdown(EditorToolContext *ctx, void *user_data)
{
    MyTool *tool = (MyTool *)user_data;
    (void)ctx;
    tool->last_entity = ECS_INVALID_ENTITY;
}
```

Initialize the registry with an arena and context, then pass a complete `EditorTool` to `editor_tool_register`. `on_shutdown` runs only for successfully registered tools. Shut down the registry before invalidating its arena. Registration, shutdown, and reinitialization must leave no active callbacks or resources behind.

## Data, reflection, and GUI

- Give editable structures `FieldDescriptor` and `StructDescriptor` metadata.
- Use `ctx->reflection` to share types with the dynamic Inspector.
- Do not expose Nuklear types in public tool APIs.
- `ctx->gizmos` draws helper lines and rectangles through callbacks, not Raylib in core logic.
- `ctx->tilemap` permits map reads; perform world edits through the Command Bus.

## Undo/Redo and saving

Every project-data mutation should be one command with persistent payload in `ctx->editor->commands.arena`. Preserve previous and next state, reject edits outside EDIT, and never retain frame memory in history. A batch operation, such as linking a complete enemy wave, should occupy one history entry.

JSON must be deterministic: alphabetical object keys, stable array order, explicit `schema_version`, full validation, and atomic file replacement. Round-trip must not require manual corrections or restart. Stable relation IDs are preferable to array indices that change after removal.

## PLAY and tests

Separate tool definition from execution. Editor data should be saveable in EDIT, while execution uses existing events, flags, and systems. A headless test should cover:

1. successful and failed registration, duplicates, capacity, shutdown order, and reinit;
2. Do/Undo/Redo, including data ordering after removal;
3. deterministic JSON, malformed data, and entity validation;
4. relation execution in PLAY and after reload;
5. no Release dependency on the tool.

Run `engine_editor_tool_headless` and full CTest on MSVC, GCC, and Clang. Building `engine_editor` checks panel integration, while the separate `engine_game` build confirms tools are excluded from Release.

## Further tools

- **Dialogues:** nodes and edges with stable IDs, invalid-edge validation, and choice previews in PLAY.
- **Enemy waves:** spawn points, entity groups, delays, and one command for a complete wave configuration.
- **Patrol curves:** control points, gizmos, reachability validation, and path preview without mutating simulation in EDIT.

The reference is `src/editor/tools/tool_trigger_switch.c`: it changes neither ECS nor the engine loop, but supplies relation data, validation, saving, and execution through existing `EventQueue`/`WorldFlags` APIs.
