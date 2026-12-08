import { randomBytes } from 'node:crypto';
import { createReadStream } from 'node:fs';
import { stat } from 'node:fs/promises';
import http from 'node:http';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createEditorApi } from './api.js';

const here = path.dirname(fileURLToPath(import.meta.url));
const root = process.env.EDITOR_PROJECT_ROOT || path.resolve(here, '../../..');
const webRoot = process.env.EDITOR_WEB_ROOT || path.resolve(here, '../../web/dist');
const port = Number(process.env.PORT || 7100);
const token = process.env.EDITOR_SESSION_TOKEN || randomBytes(24).toString('base64url');
const api = createEditorApi({ root, token });
const contentTypes: Record<string, string> = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.css': 'text/css', '.svg': 'image/svg+xml', '.png': 'image/png', '.woff2': 'font/woff2' };

const server = http.createServer(async (req, res) => {
  if ((req.url ?? '').startsWith('/api/')) { await api(req, res); return; }
  try {
    const pathname = decodeURIComponent(new URL(req.url ?? '/', 'http://localhost').pathname);
    let filename = path.resolve(webRoot, `.${pathname === '/' ? '/index.html' : pathname}`);
    if (!filename.startsWith(`${path.resolve(webRoot)}${path.sep}`)) { res.writeHead(403); res.end(); return; }
    try { if (!(await stat(filename)).isFile()) throw new Error('not file'); }
    catch { filename = path.join(webRoot, 'index.html'); }
    res.writeHead(200, { 'Content-Type': contentTypes[path.extname(filename)] || 'application/octet-stream', 'Cache-Control': 'no-cache' });
    createReadStream(filename).pipe(res);
  } catch { res.writeHead(404); res.end(); }
});
server.listen(port, '127.0.0.1', () => console.log(`Hybrid Human AI 2D editor: http://127.0.0.1:${port}/`));
