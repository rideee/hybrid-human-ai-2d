# User and LLM workflow

**Polski:** [USER_LLM_WORKFLOW.pl.md](USER_LLM_WORKFLOW.pl.md)

## Human responsibilities

Set one observable goal, provide constraints and assets, approve stage transitions, and review behavior rather than generated prose. Every substantive request should identify affected data and an acceptance check. Do not approve a stage while required CI is red or pending.

## Starting prompt

```text
Read PROJECT_STATUS.md, docs/LLM_ENGINE_MANUAL.md, the relevant public headers,
implementations, and tests. Implement <one atomic goal>. Preserve C11, arena ownership,
stable simulation order, and Release independence from the editor. Add regression tests,
update English and Polish documentation and project memory, then build and run all tests.
Report evidence and blockers separately. Commit and push the verified change.
```

For a component, name its fields, valid ranges, owning arena, and serialization/editability. For a tool, name its project data, GUI workflow, Undo/Redo unit, PLAY behavior, and headless cases. For a bug, provide the failing input and expected result; request a regression test before the fix.

## Work cycle

1. **Inspect:** agent reads current memory and exact contracts; no API guessing.
2. **Implement:** smallest coherent code and test change, without unrelated refactoring.
3. **Verify locally or remotely:** clean build, warnings as errors, full CTest, and Release production run.
4. **Document:** equivalent English/Polish updates, including data-version changes.
5. **Publish:** atomic commit pushed to `main`; no generated binaries or temporary logs.
6. **Accept:** green CI is recorded in project memory. The user approves the next stage.

## User build route

Install CMake 3.20+, Git, and GCC, Clang, or MSVC. Use the commands in `LLM_ENGINE_MANUAL.md`. For the visual editor configure `-DENGINE_WITH_RAYLIB=ON -DENGINE_DEVELOPER=ON`; run `engine_editor`. For a headless-only machine leave Raylib OFF. See `PRODUCTION_PIPELINE.md` for map editing, manifest, packing, and Release.

## Acceptance checklist

- Requested behavior is implemented and error paths are covered.
- Relevant old tests and new regression tests pass.
- MSVC, GCC, and Clang compile with warnings as errors.
- `engine_game` runs from a pack without editor working files.
- Memory lifetime and deterministic order are documented where relevant.
- Both documentation languages and both project-memory files agree.
- Repository status is clean after commit/push and CI run ID is recorded.

## Escalation

If requirements conflict, stop and ask before choosing a public contract. If CI fails, preserve the failing evidence, correct the cause, and rerun; never weaken a test merely to obtain green. If local tools are missing, remote CI is valid evidence but must be identified as such.
