# Local web editor

**Polski:** [WEB_EDITOR.pl.md](WEB_EDITOR.pl.md)

The web editor is the new human-facing workspace for Hybrid Human AI 2D. The C engine remains authoritative for simulation and validation; project JSON files on disk remain the source of truth.

The complete migration plan is in [WEB_EDITOR_PLAN.md](WEB_EDITOR_PLAN.md).

## Stage 1 status

Stage 1 of 8 provides the application shell and safe JSON workflow. It is not yet a visual map editor. Canvas map editing and the first Lantern Run compatibility pass are Stage 2.

Implemented now:

- React + TypeScript + Vite workstation with responsive PL/EN navigation;
- local Node.js API for reading and atomically saving project JSON;
- deterministic key ordering, SHA-256 revisions, and stale-write rejection;
- clean/dirty state, Save and Reload controls;
- versioned LLM tool-opening requests with selection, highlight, description, and explicit expected user action;
- live tool activity through Server-Sent Events;
- loopback-only listening, local-origin checks, session tokens, path containment, JSON-only file access, and a 1 MiB request limit.

Not implemented yet: visual map tools, full schemas, C-backed validation, Undo/Redo, asset previews, conflict resolution UI, file watching, or allowlisted process execution.

## Requirements

- Node.js **20.19 or newer** (Node 22 LTS recommended);
- npm included with Node.js;
- a current desktop browser.

The C toolchain is not required for this Stage 1 shell. It remains required for the engine, Lantern Run, and C validation.

## Run locally

From the repository root:

```sh
cd editor
npm install
npm run dev
```

Open `http://127.0.0.1:7100/`. Vite binds only to the loopback interface. The default document is `editor/examples/stage1.json`.

Use **Save changes** after editing valid JSON. A conflict produces an error instead of silently overwriting another revision. **Reload** rereads the file; do not use it to discard unsaved work unless that is your intention.

## LLM handoff example

Keep the editor server running, then execute this from `editor/`:

```sh
npm run open-tool -- editor/examples/stage1.json "Review the highlighted workshop and approve the village layout."
```

The CLI sends a versioned request to `/api/tools/open`. The interface selects the map tool and document, highlights `workshop`, and presents the expected action. This is direct tool orchestration, not simulated mouse input.

Set `EDITOR_URL` only when the local editor uses a different local address or port.

## Build and production smoke test

```sh
cd editor
npm test
npm run lint --workspace web
npm run build
npm start
```

Then open `http://127.0.0.1:7100/`. Stop the server with `Ctrl+C` when finished.

`npm start` serves `web/dist` and the API from the same local Node process. Optional environment variables:

| Variable | Purpose | Default |
|---|---|---|
| `PORT` | Local HTTP port | `7100` |
| `EDITOR_PROJECT_ROOT` | Explicit project root | Repository root |
| `EDITOR_WEB_ROOT` | Built frontend directory | `editor/web/dist` |
| `EDITOR_SESSION_TOKEN` | Externally supplied session token | Random per process |

Do not expose this development server to a LAN or the public internet.

## API contract

Protocol version: **1**. Except for `GET /api/session`, API requests require `Authorization: Bearer <token>`. The SSE endpoint also accepts the token as a query parameter because the browser `EventSource` API cannot set authorization headers.

| Endpoint | Purpose |
|---|---|
| `GET /api/session` | Establish a local browser session and read protocol version |
| `GET /api/project` | Read local project display metadata |
| `GET /api/document?path=<relative-json>` | Read parsed data and current revision |
| `PUT /api/document` | Atomically save `{ path, data, baseRevision, author }` |
| `POST /api/tools/open` | Open a tool with an `OpenToolRequest` |
| `GET /api/activities` | Read the in-memory session activity list |
| `GET /api/events?token=<token>` | Receive `tool-open` and `document-saved` events |

Paths must be relative `.json` paths inside the project. Absolute paths, traversal, symlink escapes, malformed JSON, and stale revisions are rejected. The current activity list is session-local and disappears when the server restarts.

## Security boundary

This backend is intended for one trusted local user and a trusted local LLM process. It does not provide accounts, remote collaboration, arbitrary shell execution, or unrestricted filesystem access. Keep project content trusted: opening a project grants the local service JSON access within that project tree.

## Verification evidence

Stage 1 was verified locally on 2026-12-08:

- 6/6 server tests passed;
- TypeScript and Vite production build passed;
- ESLint passed;
- real browser Save, Reload, tool navigation, PL/EN, LLM handoff, and responsive layout were exercised with no JavaScript runtime errors;
- production static assets and API loaded successfully;
- `npm audit` reported 0 vulnerabilities at the time of verification.

Full multi-compiler CI is reserved for a concrete need or the release gate, according to the approved testing policy.
