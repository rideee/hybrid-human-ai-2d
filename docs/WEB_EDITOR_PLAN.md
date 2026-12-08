# LLM-orchestrated web editor implementation plan

**Polski:** [WEB_EDITOR_PLAN.pl.md](WEB_EDITOR_PLAN.pl.md)

Status: **Stage 2 of 8 implemented and locally verified; Stage 3 awaits user approval**
Project: Hybrid Human AI 2D  
First complete acceptance target: **Lantern Run**  
Delivery model: **8 stages**, each ending primarily with local verification, documentation, commit, publication, and user approval before the next stage. Full CI runs before release or when a concrete need requires it.

## 1. Goal and governing principle

Replace the Nuklear graphical editor with a modern local web editor for humans while retaining the engine and automation tools in C. Humans, the LLM, and the runtime must use the same versioned JSON data without manually rewriting generated files.

The editor is a set of tools that the LLM opens according to user needs. For example, after “create a village map and show it in the editor,” the model creates or modifies project data, opens the map editor with the correct file, highlights the relevant area, and clearly states what it expects the user to do.

**Project files on disk are the source of truth, not React state, the Node backend, or a second game implementation in JavaScript.**

## 2. Approved scope

- Local Node.js backend and React + TypeScript interface available through `localhost`.
- Complete editing of maps, scenes, entities, components, prefabs, assets, and gameplay relations.
- Automatic refresh after LLM changes and protection of unsaved human work.
- Autonomous tool opening and switching by the LLM with a clear description of the expected action.
- Switchable PL/EN interface; API identifiers and JSON keys remain untranslated.
- Existing JSON formats and Lantern Run compatibility retained.
- Validators, tests, the game, and packaging launchable from the editor.
- Nuklear removed only after proven feature parity and user acceptance.

### Outside the first milestone

- Public hosting, user accounts, and real-time online collaboration.
- Porting the engine or deterministic simulation to JavaScript.
- Embedding the Raylib runtime in a browser canvas.
- C code editing as a full IDE; the editor may link to files and launch tools but does not replace a development environment.
- Multiplayer, mobile editing, and unrestricted backend filesystem access.

## 3. Target architecture

### 3.1 Modules

- `editor/web/` — React, TypeScript, Vite, tool views, and local draft state.
- `editor/server/` — local Node.js/TypeScript backend, project API, atomic saving, file watching, events, and permitted process execution.
- `editor/shared/` — shared TypeScript contracts, JSON schemas, tool-opening commands, and frontend/backend event types.
- `src/editor/` and `engine_editor_core` — existing C logic retained during migration; contracts are reused or moved incrementally without changing the deterministic core.
- `assets/`, `game/`, `include/`, `tools_cli/` — existing data sources, runtime, and validators.

Directory layout may be refined in Stage 1 without changing public engine APIs.

### 3.2 Frontend

- React handles the project panel, lists, forms, Inspector, dialogs, and localization.
- The map and scene use Canvas 2D or a specialized web renderer; individual tiles are not DOM elements.
- Views share a common layout: toolbar, project navigation, workspace, Inspector, and message panel.
- The editor keeps zoom, pan, selection, and active tool independent of disk data.
- Every edit is a Do/Undo/Redo command; history is not part of saved JSON unless a separate project contract says otherwise.

### 3.3 Backend

The backend exposes only operations related to the selected project directory:

- project structure, map, metadata, and asset reads,
- validated atomic JSON writes with deterministic key order,
- hash-based file revision and conflict detection,
- file-change and open-tool events through WebSocket/SSE,
- explicitly permitted validators, tests, builds, and game execution,
- delivery of tool-opening requests to the active browser session.

The backend contains no gameplay rules or second ECS implementation. It invokes C tools when authoritative validation or transformation is required.

### 3.4 Local security

- Bind only to `127.0.0.1`/`::1` by default; no open LAN server without separate approval.
- Access restricted to an explicitly selected project directory.
- Path normalization, path traversal blocking, prevention of links escaping the project, and no executable writes through ordinary data APIs.
- An allowlist of commands instead of executing arbitrary browser-supplied commands.
- Session token for APIs/events and headers limiting unwanted requests from other sites.
- Data-size limits, controlled child-process shutdown, and readable logs without secrets.

## 4. Shared data contract

### 4.1 Compatibility

- Existing Lantern Run files remain readable without manual conversion.
- Every new schema version has an explicit number, migration, and valid/invalid-data tests.
- Stable entity, prefab, trigger, and asset IDs cannot change during an ordinary save.
- Saving is deterministic and atomic and never leaves partially overwritten JSON.
- C remains the final authority on data accepted by the game; TypeScript provides fast supplementary validation.

### 4.2 Editor metadata

Separate versioned metadata describes:

- C-reflected component and field types,
- constraints, defaults, enums, and required dependencies,
- entity types and asset relations,
- editor tools capable of handling each type,
- information needed to generate Inspectors without duplicating logic in React.

The metadata generator should use C descriptors wherever possible. Manually duplicated field lists are allowed only as documented exceptions with synchronization tests.

### 4.3 Human–LLM collaboration

Every open document has a revision and clean/dirty state.

- External change with a clean document: automatically reload and preserve selection if the object still exists.
- External change with unsaved edits: never overwrite silently; show differences and let the user choose their version, the external version, or consciously save a new version.
- LLM API writes use the same revision mechanism as human writes.
- Operations identify their author (`human`, `llm`, `migration`, `validator`) and provide a readable session-history description.

## 5. LLM tool orchestration

The LLM does not simulate clicks. It uses a local versioned tool-opening request containing at least:

- project identifier,
- tool (`map`, `scene`, `inspector`, `assets`, `gameplay`, `validation`),
- document path,
- optional entity/tile/asset selection,
- area or object to highlight,
- title and description of the completed change,
- unambiguous expected user action,
- priority and whether opening may interrupt current editing.

Example meaning: “I created the village in `assets/maps/village.json`. Review the highlighted entrance and building placement, then save the map or tell me what to change.”

UX rules:

- The editor clearly shows that the LLM opened the view.
- The expected action appears in the task panel, not only in chat.
- Unsaved work is never closed without warning.
- The model may open the appropriate view, but the user retains control over conflict saves and expensive operations.
- Model actions are undoable or preceded by a restorable revision/copy.

## 6. Functional modules

1. **Project Dashboard** — project opening, save state, recent documents, validation, and LLM activity.
2. **Map Editor** — layers, chunks, single/rectangle/flood/eraser/eyedropper/prefab brushes, autotiling, tile properties, grid, pan/zoom, and Undo/Redo.
3. **Scene / Entity Editor** — entity creation, duplication, deletion, selection, placement, and stable IDs.
4. **Inspector** — every C field type, range validation, components, and Undo/Redo.
5. **Prefab Editor** — definitions, instances, change application, and relation preservation.
6. **Asset Browser** — textures, audio, tilesets, JSON, preview, references, and manifests.
7. **Gameplay Tools** — checkpoints, start/exit, enemies, flags, switches, gates, and trigger_switch relations.
8. **Validation & Run** — C validation results, tests, build, Lantern Run launch, logs, and packaging.
9. **LLM Activity** — change author/scope, opened tools, expected action, and conflicts.

## 7. Delivery stages

### Stage 1 of 8 — Foundation, contracts, and application shell

**Implementation**

- Create the React/TypeScript/Vite frontend, Node backend, and shared types.
- Add secure project opening, sample JSON read/write, revisions, and atomic saving.
- Define the LLM tool-opening contract and initial local-browser integration.
- Build the application layout, tool routing, user-task panel, and PL/EN foundation.
- Document dependencies, `npm run dev`, production build, and security rules.

**Acceptance**

- The user opens a project and saves test JSON without changing its semantics.
- The LLM opens the requested document and displays the expected action.
- No writes outside the project or arbitrary API command execution are possible.
- Backend/frontend contract tests pass locally.

### Stage 2 of 8 — Complete map editor and initial Lantern Run compatibility

**Implementation**

- Implement the map Canvas, pan/zoom, grid, layers, and all existing brushes.
- Add tile properties, autotiling, rectangle/flood/prefab operations, and the frontend Command Bus.
- Open and save `assets/platformer/maps/level01.json` without data loss.
- Add C validation, round-trip tests, and basic large-map handling.

**Acceptance**

- The user completes the full Lantern Run level-editing cycle and runs the existing game on saved data.
- Undo/Redo restores the exact document, and saving is deterministic.
- The LLM creates a village map and opens it with a highlighted area and acceptance instructions.
- Existing map and game tests pass.

### Stage 3 of 8 — Scene, entities, Inspector, and prefabs

**Implementation**

- Add scene hierarchy, entity manipulation, selection, and component preview.
- Generate field metadata from C reflection and build a universal Inspector.
- Support adding/removing components, entity deletion, duplication, and prefabs.
- Preserve exact state restoration through Undo/Redo.

**Acceptance**

- Every field type in the current Inspector is editable and validated.
- Lantern Run entities and components can be changed without manual JSON editing.
- ECS/prefab round-trips and boundary tests pass in C and web.
- The LLM opens a specific entity and highlights a field requiring a user decision.

### Stage 4 of 8 — Assets and complete gameplay tools

**Implementation**

- Add the Asset Browser, texture/audio preview, references, and manifest editing.
- Implement start, exit, checkpoint, enemy, flag, and trigger_switch editing.
- Add graphical source-to-gate linking, entity validation, and stable relation IDs.
- Preserve compatibility with existing C tool formats.

**Acceptance**

- The entire Lantern Run level, including objectives and assets, can be configured without Nuklear.
- Broken references and invalid relations are identified before launch.
- Deterministic save, validation, and Undo/Redo tests pass.

### Stage 5 of 8 — Full synchronization and LLM orchestration

**Implementation**

- Add file watching, event channel, change authors, and automatic clean-document reload.
- Implement revision conflicts, difference preview, and unsaved-work protection.
- Extend tool opening with selection, highlighting, priorities, and LLM action history.
- Add multi-document scenarios and request queueing without losing context.

**Acceptance**

- LLM changes appear automatically in the appropriate view.
- A conflict never silently loses human work.
- The user always sees what the model changed and which action it expects.
- Integration tests cover simultaneous changes, reconnect, and editor close/restart.

### Stage 6 of 8 — Validation, execution, and production pipeline

**Implementation**

- Add one-click validators, tests, builds, and Lantern Run execution.
- Integrate manifests, `.hha` packaging, and C-tool result reporting.
- Add process control, logs, cancellation, and compilation-error handling.
- Confirm that Release does not depend on Node, React, or loose editor data.

**Acceptance**

- The user goes from editing to running the game with one button.
- A validation error leads to the specific file/object in the editor.
- Production Release and all existing C tests pass without the web editor.
- The LLM can open the error panel and identify the required correction.

### Stage 7 of 8 — UX, PL/EN, accessibility, and resilience

**Implementation**

- Polish a dark/light or consistent professional theme, shortcuts, menus, focus, and desktop responsiveness.
- Complete PL/EN translations and language-switch tests without state loss.
- Add keyboard operation, readable contrast, labels, and baseline accessibility.
- Test map/scene performance, limits, invalid data, and long sessions.

**Acceptance**

- Major operations are keyboard accessible with consistent shortcuts.
- PL/EN coverage is complete; technical identifiers remain stable.
- No dead controls, selection loss, or uncontrolled memory growth occurs in acceptance scenarios.
- Performance results are recorded as environment measurements, not universal promises.

### Stage 8 of 8 — Parity, Nuklear removal, and release

**Implementation**

- Build a comparison matrix covering every Nuklear/`engine_editor` feature in the new editor.
- Run the complete Lantern Run scenario: the LLM creates a village map, opens tools, the human edits, saves, runs, and accepts the game.
- Remove Nuklear targets, sources, and dependencies only after parity acceptance; retain required `engine_editor_core` logic and headless tests.
- Update architecture, manuals, LLM guides, README, and project memory.
- Perform a clean build and prepare a versioned release.

**Acceptance**

- No feature required for complete Lantern Run editing regresses.
- The project builds without Nuklear, and game Release remains independent of all editor tools.
- C, backend, frontend, and E2E tests pass locally and in CI.
- The user accepts the graphical workflow before the milestone is marked complete.

## 8. Test strategy

- **C:** existing headless tests, round-trips, deterministic JSON, ECS, maps, trigger_switch, production, and Lantern Run.
- **Backend:** paths, security, atomic writes, revisions, conflicts, file watching, and process control.
- **Frontend:** commands, Undo/Redo, forms, localization, tool routing, and document state.
- **Integration:** LLM/tool request → open view → JSON change → C validator → game.
- **E2E:** browser automation for primary workflows plus separate manual graphical tests.
- **Pre-release CI:** MSVC, GCC, and Clang for C; supported Node version for backend/frontend; production application build. Full CI is not run routinely after every stage.
- Every fixed crash or data-loss bug first requires a regression reproduction.

## 9. Performance and reliability

- Render only the visible map/scene area; do not create DOM elements for every tile.
- Avoid copying the entire document on every mouse movement; updates and history have controlled size.
- Debounce writes only for explicitly automatic operations; ordinary Save remains predictable.
- The backend limits concurrent builds and closes processes correctly on exit.
- Refine performance criteria after Stage 2 measurements on a representative map and development machine.

## 10. Documentation and delivery

Every stage updates EN/PL documentation, project memory, launch instructions, contracts, and tests together. Commits are atomic and published to `main` after local verification. A full GitHub Actions result is required before release; earlier CI runs occur only for a concrete need.

During delivery, announce **“Stage X of 8 — name”** and ask approval before starting the next stage. Swarm is optional only for independent modules after shared contracts are fixed; the parent agent remains responsible for integration.

## 11. Indicative effort

| Scope | Estimate |
|---|---:|
| Stage 1 — foundation | 2–4 working days |
| Stage 2 — maps | 4–7 days |
| Stage 3 — scene/Inspector/prefabs | 4–6 days |
| Stage 4 — assets/gameplay | 3–5 days |
| Stage 5 — synchronization/LLM | 3–5 days |
| Stage 6 — pipeline | 2–4 days |
| Stage 7 — UX and resilience | 3–5 days |
| Stage 8 — migration and release | 2–3 days |

The complete scope is estimated at **23–39 working days**, depending on visual quality, prefab depth, and integration corrections. The first useful map workflow arrives after Stage 2; estimates do not replace scope review after every stage.

## 12. Final definition of done

The milestone is complete when the LLM can create a complete Lantern Run level, open the appropriate tool with a clear human action, and the user can safely modify every level datum in the PL/EN editor, save it, run validation, and play without manual JSON editing. External changes cause no work loss, all tests pass, Nuklear is no longer required, and game Release remains standalone.
