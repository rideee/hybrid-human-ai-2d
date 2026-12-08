import { randomBytes } from 'node:crypto';
import type { IncomingMessage, ServerResponse } from 'node:http';
import { createEditorApi } from './api.js';

interface EditorVitePlugin {
  name: string;
  configureServer(server: { middlewares: { use(handler: (req: IncomingMessage, res: ServerResponse, next: () => void) => void): void } }): void;
}

export function editorApiPlugin(projectRoot: string): EditorVitePlugin {
  const token = process.env.EDITOR_SESSION_TOKEN || randomBytes(24).toString('base64url');
  return {
    name: 'hha2d-local-editor-api',
    configureServer(server) {
      const root = process.env.EDITOR_PROJECT_ROOT || projectRoot;
      const api = createEditorApi({ root, token });
      server.middlewares.use((req, res, next) => {
        if ((req.url ?? '').startsWith('/api/')) void api(req, res);
        else next();
      });
    },
  };
}
