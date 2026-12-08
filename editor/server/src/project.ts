import { createHash, randomUUID } from 'node:crypto';
import { mkdir, open, readFile, realpath, rename, stat } from 'node:fs/promises';
import path from 'node:path';
import type { EditorDocument, SaveDocumentResponse } from '@hha2d/shared';

export class HttpError extends Error {
  status: number;
  code: string;
  current?: EditorDocument;

  constructor(status: number, code: string, message: string, current?: EditorDocument) {
    super(message);
    this.status = status;
    this.code = code;
    this.current = current;
  }
}

function revisionOf(bytes: Buffer): string {
  return createHash('sha256').update(bytes).digest('hex');
}

export function canonicalJson(value: unknown): string {
  const normalize = (entry: unknown): unknown => {
    if (Array.isArray(entry)) return entry.map(normalize);
    if (typeof entry === 'object' && entry !== null) {
      return Object.fromEntries(Object.entries(entry as Record<string, unknown>)
        .sort(([a], [b]) => a.localeCompare(b, 'en'))
        .map(([key, child]) => [key, normalize(child)]));
    }
    return entry;
  };
  return `${JSON.stringify(normalize(value), null, 2)}\n`;
}

export class ProjectStore {
  private canonicalRoot?: Promise<string>;
  private readonly root: string;

  constructor(root: string) { this.root = root; }

  async projectRoot(): Promise<string> {
    this.canonicalRoot ??= realpath(path.resolve(this.root));
    return this.canonicalRoot;
  }

  private async resolveJson(relativePath: string, allowMissing = false): Promise<string> {
    if (!relativePath || relativePath.includes('\0') || path.isAbsolute(relativePath) || !relativePath.endsWith('.json')) {
      throw new HttpError(400, 'INVALID_PATH', 'A relative .json path is required.');
    }
    const root = await this.projectRoot();
    const candidate = path.resolve(root, relativePath);
    const relation = path.relative(root, candidate);
    if (relation.startsWith('..') || path.isAbsolute(relation)) {
      throw new HttpError(403, 'PATH_OUTSIDE_PROJECT', 'The path leaves the project root.');
    }
    try {
      const target = allowMissing ? path.dirname(candidate) : candidate;
      const resolved = await realpath(target);
      const realRelation = path.relative(root, resolved);
      if (realRelation.startsWith('..') || path.isAbsolute(realRelation)) {
        throw new HttpError(403, 'PATH_OUTSIDE_PROJECT', 'Symbolic links may not leave the project root.');
      }
      if (allowMissing) {
        const parentRelation = path.relative(root, resolved);
        const parentCandidate = path.dirname(candidate);
        if (parentRelation !== path.relative(root, parentCandidate)) {
          throw new HttpError(403, 'PATH_OUTSIDE_PROJECT', 'The parent path is not canonical.');
        }
      }
    } catch (error) {
      if (error instanceof HttpError) throw error;
      if (allowMissing && (error as NodeJS.ErrnoException).code === 'ENOENT') return candidate;
      throw new HttpError(404, 'DOCUMENT_NOT_FOUND', 'The JSON document does not exist.');
    }
    return candidate;
  }

  async read(relativePath: string): Promise<EditorDocument> {
    const filename = await this.resolveJson(relativePath);
    const bytes = await readFile(filename);
    let data: unknown;
    try { data = JSON.parse(bytes.toString('utf8')); }
    catch { throw new HttpError(422, 'INVALID_STORED_JSON', 'The file does not contain valid JSON.'); }
    return { path: relativePath.replaceAll('\\', '/'), data, revision: revisionOf(bytes) };
  }

  async save(relativePath: string, data: unknown, baseRevision: string): Promise<SaveDocumentResponse> {
    if (!/^[a-f0-9]{64}$/.test(baseRevision)) throw new HttpError(400, 'INVALID_REVISION', 'A valid base revision is required.');
    const filename = await this.resolveJson(relativePath);
    const current = await this.read(relativePath);
    if (current.revision !== baseRevision) {
      throw new HttpError(409, 'REVISION_CONFLICT', 'The document changed on disk.', current);
    }
    const serialized = canonicalJson(data);
    if (Buffer.byteLength(serialized) > 1024 * 1024) throw new HttpError(413, 'DOCUMENT_TOO_LARGE', 'JSON exceeds 1 MiB.');
    const temporary = `${filename}.${randomUUID()}.tmp`;
    const handle = await open(temporary, 'wx', 0o600);
    try {
      await handle.writeFile(serialized, 'utf8');
      await handle.sync();
    } finally { await handle.close(); }
    await rename(temporary, filename);
    await stat(filename);
    return { path: current.path, data, revision: revisionOf(Buffer.from(serialized)), savedAt: new Date().toISOString() };
  }

  async ensureExample(relativePath: string): Promise<void> {
    const filename = await this.resolveJson(relativePath, true);
    await mkdir(path.dirname(filename), { recursive: true });
  }
}
