import { randomUUID } from 'node:crypto';
import type { IncomingMessage, ServerResponse } from 'node:http';
import { MAX_JSON_BYTES, isOpenToolRequest, type ApiErrorBody, type SaveDocumentRequest, type ToolActivity } from '@hha2d/shared';
import { HttpError, ProjectStore } from './project.js';

interface ApiOptions { root: string; token: string; projectName?: string }
type EventClient = (event: string, data: unknown) => void;

function localAddress(address: string | undefined): boolean {
  return address === '127.0.0.1' || address === '::1' || address === '::ffff:127.0.0.1' || address === undefined;
}

function json(res: ServerResponse, status: number, body: unknown): void {
  const bytes = Buffer.from(JSON.stringify(body));
  res.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8', 'Content-Length': bytes.length, 'Cache-Control': 'no-store' });
  res.end(bytes);
}

async function body(req: IncomingMessage): Promise<unknown> {
  const chunks: Buffer[] = [];
  let size = 0;
  for await (const chunk of req) {
    const bytes = Buffer.from(chunk);
    size += bytes.length;
    if (size > MAX_JSON_BYTES) throw new HttpError(413, 'REQUEST_TOO_LARGE', 'Request exceeds 1 MiB.');
    chunks.push(bytes);
  }
  try { return JSON.parse(Buffer.concat(chunks).toString('utf8')); }
  catch { throw new HttpError(400, 'INVALID_JSON', 'Request body must be valid JSON.'); }
}

function validOrigin(req: IncomingMessage): boolean {
  const origin = req.headers.origin;
  if (!origin) return true;
  try { return ['127.0.0.1', 'localhost', '[::1]'].includes(new URL(origin).hostname); }
  catch { return false; }
}

export function createEditorApi(options: ApiOptions) {
  const store = new ProjectStore(options.root);
  const clients = new Set<EventClient>();
  const activities: ToolActivity[] = [];
  const emit = (event: string, data: unknown) => clients.forEach((client) => client(event, data));

  return async function handle(req: IncomingMessage, res: ServerResponse): Promise<void> {
    const base = 'http://localhost';
    const url = new URL(req.url ?? '/', base);
    try {
      if (!localAddress(req.socket.remoteAddress)) throw new HttpError(403, 'LOCAL_ONLY', 'Only loopback clients are accepted.');
      if (!validOrigin(req)) throw new HttpError(403, 'INVALID_ORIGIN', 'Only local editor origins are accepted.');
      if (req.method === 'OPTIONS') { res.writeHead(204, { Allow: 'GET,PUT,POST,OPTIONS' }); res.end(); return; }
      if (url.pathname === '/api/session' && req.method === 'GET') {
        json(res, 200, { token: options.token, protocolVersion: 1 });
        return;
      }
      const authorized = req.headers.authorization === `Bearer ${options.token}` || url.searchParams.get('token') === options.token;
      if (!authorized) throw new HttpError(401, 'UNAUTHORIZED', 'A valid editor session token is required.');

      if (url.pathname === '/api/project' && req.method === 'GET') {
        const root = await store.projectRoot();
        json(res, 200, { name: options.projectName ?? 'Hybrid Human AI 2D', rootName: root.split(/[\\/]/).pop(), defaultDocument: 'assets/platformer/maps/level01.json', protocolVersion: 1 });
      } else if (url.pathname === '/api/document' && req.method === 'GET') {
        json(res, 200, await store.read(url.searchParams.get('path') ?? ''));
      } else if (url.pathname === '/api/document' && req.method === 'PUT') {
        const input = await body(req) as Partial<SaveDocumentRequest>;
        if (typeof input.path !== 'string' || typeof input.baseRevision !== 'string' || !('data' in input)
          || !['human', 'llm', 'migration', 'validator'].includes(input.author ?? '')) {
          throw new HttpError(400, 'INVALID_SAVE', 'Path, data, baseRevision and a valid author are required.');
        }
        const saved = await store.save(input.path, input.data, input.baseRevision);
        emit('document-saved', { path: saved.path, revision: saved.revision, author: input.author });
        json(res, 200, saved);
      } else if (url.pathname === '/api/tools/open' && req.method === 'POST') {
        const input = await body(req);
        if (!isOpenToolRequest(input)) throw new HttpError(400, 'INVALID_TOOL_REQUEST', 'The tool-opening request is invalid.');
        if (input.projectId !== 'local') throw new HttpError(404, 'PROJECT_NOT_FOUND', 'Only the local project is available.');
        await store.read(input.path);
        const activity: ToolActivity = { ...input, id: randomUUID(), author: 'llm', createdAt: new Date().toISOString() };
        activities.unshift(activity);
        if (activities.length > 50) activities.pop();
        emit('tool-open', activity);
        json(res, 202, activity);
      } else if (url.pathname === '/api/activities' && req.method === 'GET') {
        json(res, 200, activities);
      } else if (url.pathname === '/api/events' && req.method === 'GET') {
        res.writeHead(200, { 'Content-Type': 'text/event-stream', 'Cache-Control': 'no-cache', Connection: 'keep-alive', 'X-Accel-Buffering': 'no' });
        res.write(': connected\n\n');
        const client: EventClient = (event, data) => res.write(`event: ${event}\ndata: ${JSON.stringify(data)}\n\n`);
        clients.add(client);
        req.on('close', () => clients.delete(client));
      } else {
        throw new HttpError(404, 'API_NOT_FOUND', 'The API endpoint does not exist.');
      }
    } catch (error) {
      const status = error instanceof HttpError ? error.status : 500;
      const payload: ApiErrorBody = error instanceof HttpError
        ? { error: error.message, code: error.code, current: error.current }
        : { error: 'Internal editor error.', code: 'INTERNAL_ERROR' };
      if (!res.headersSent) json(res, status, payload);
      else res.end();
    }
  };
}
