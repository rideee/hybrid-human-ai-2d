# Documentation validation record

**Polski:** [DOCUMENTATION_VALIDATION.pl.md](DOCUMENTATION_VALIDATION.pl.md)

Date: 2026-12-08. Scope: Stage 12 documentation-only stabilization; implementation remains version `0.12.0`.

## Automated checks

- Extracted function-like public names from all 23 headers in `include/engine/` and compared them with both API references: **0 missing names in either language**.
- Checked relative Markdown targets in 26 root/docs files, including ADRs: **0 broken local links**.
- `git diff --check` was run before publication.
- Compilation and runtime evidence come from GitHub Actions, not an unavailable local C compiler. Final run IDs are recorded in project memory.

## Documentation-only onboarding rehearsal

Starting from the links in `README.md`, the route `PROJECT_STATUS` → `LLM_ENGINE_MANUAL` → architecture/API/data/tool guides provides the following without inventing contracts:

1. **Component:** define plain C data and a unique ID in `game/`; register exact size/alignment with `ecs_register_component`; add `FieldDescriptor`/`StructDescriptor` when reflected; validate generational entity IDs.
2. **System:** pass explicit context/storage, preserve fixed system order, use arena-backed transient memory, consume FIFO events stably, and keep Raylib/Nuklear outside the core.
3. **Test:** add a focused `tools_cli/test_*` executable and CTest registration; cover success, malformed input, capacity/lifetime boundaries, and deterministic repetition; run Debug and packed Release CI.
4. **Tool:** implement `EditorTool` lifecycle, GUI-independent data/logic, Command Bus Undo/Redo, deterministic versioned JSON, optional Nuklear panel, and headless PLAY validation per `TOOL_CREATION_GUIDE`.
5. **Delivery:** update both languages and project memory, remove generated artifacts, commit/push, and wait for green CI before acceptance.

This was a documentation-only walkthrough performed in the current maintenance session, **not an independent external LLM session**. It validates discoverability and internal consistency, not the stronger claim that a separate model completed code unaided. No public contract or runtime behavior was changed by this rehearsal.

## Known measurement limitation

The Stage 11 reference scenario is too short for meaningful MSVC `clock()` phase timings. Results are recorded honestly as below resolution; no performance regression threshold is claimed.
