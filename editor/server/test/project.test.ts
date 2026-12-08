import assert from 'node:assert/strict';
import { mkdtemp, readFile, rm, writeFile } from 'node:fs/promises';
import http from 'node:http';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { createEditorApi } from '../src/api.js';
import { canonicalJson, HttpError, ProjectStore } from '../src/project.js';

async function fixture() {
  const root = await mkdtemp(path.join(os.tmpdir(), 'hha2d-editor-'));
  await writeFile(path.join(root, 'sample.json'), '{"z":1,"a":true}\n');
  return root;
}

test('canonical JSON sorts object keys and preserves arrays', () => {
  assert.equal(canonicalJson({ z: [2, 1], a: { z: 0, a: 1 } }), '{\n  "a": {\n    "a": 1,\n    "z": 0\n  },\n  "z": [\n    2,\n    1\n  ]\n}\n');
});

test('JSON save round-trips atomically with a new revision', async (t) => {
  const root = await fixture(); t.after(() => rm(root, { recursive: true, force: true }));
  const store = new ProjectStore(root);
  const original = await store.read('sample.json');
  const saved = await store.save('sample.json', { safe: true, value: 42 }, original.revision);
  assert.notEqual(saved.revision, original.revision);
  assert.deepEqual((await store.read('sample.json')).data, { safe: true, value: 42 });
  assert.equal(await readFile(path.join(root, 'sample.json'), 'utf8'), '{\n  "safe": true,\n  "value": 42\n}\n');
});

test('stale revision cannot overwrite external changes', async (t) => {
  const root = await fixture(); t.after(() => rm(root, { recursive: true, force: true }));
  const store = new ProjectStore(root);
  const original = await store.read('sample.json');
  await store.save('sample.json', { external: true }, original.revision);
  await assert.rejects(store.save('sample.json', { local: true }, original.revision), (error: unknown) => {
    assert.ok(error instanceof HttpError); assert.equal(error.status, 409); assert.equal(error.code, 'REVISION_CONFLICT'); return true;
  });
  assert.deepEqual((await store.read('sample.json')).data, { external: true });
});

test('unsafe paths and non-JSON files are rejected', async (t) => {
  const root = await fixture(); t.after(() => rm(root, { recursive: true, force: true }));
  const store = new ProjectStore(root);
  for (const unsafe of ['../outside.json', '/absolute.json', 'sample.txt', '']) {
    await assert.rejects(store.read(unsafe), (error: unknown) => error instanceof HttpError && [400, 403].includes(error.status));
  }
});

test('malformed stored JSON reports a validation error', async (t) => {
  const root = await fixture(); t.after(() => rm(root, { recursive: true, force: true }));
  await writeFile(path.join(root, 'broken.json'), '{no');
  await assert.rejects(new ProjectStore(root).read('broken.json'), (error: unknown) => error instanceof HttpError && error.code === 'INVALID_STORED_JSON');
});

test('HTTP API enforces session token and opens LLM tools', async (t) => {
  const root = await fixture(); t.after(() => rm(root, { recursive: true, force: true }));
  const server = http.createServer(createEditorApi({ root, token: 'test-token' }));
  await new Promise<void>((resolve) => server.listen(0, '127.0.0.1', resolve));
  t.after(() => new Promise<void>((resolve, reject) => server.close((error) => error ? reject(error) : resolve())));
  const address = server.address();
  assert.ok(address && typeof address === 'object');
  const base = `http://127.0.0.1:${address.port}`;
  const denied = await fetch(`${base}/api/project`);
  assert.equal(denied.status, 401);
  const response = await fetch(`${base}/api/tools/open`, { method: 'POST', headers: { Authorization: 'Bearer test-token', 'Content-Type': 'application/json' }, body: JSON.stringify({
    projectId: 'local', tool: 'map', path: 'sample.json', title: 'Review village', description: 'Draft ready.', expectedAction: 'Review the well.', priority: 'normal', interrupt: false,
  }) });
  assert.equal(response.status, 202);
  const activity = await response.json() as { id: string; author: string; path: string };
  assert.ok(activity.id); assert.equal(activity.author, 'llm'); assert.equal(activity.path, 'sample.json');
  const activities = await fetch(`${base}/api/activities`, { headers: { Authorization: 'Bearer test-token' } }).then((result) => result.json()) as unknown[];
  assert.equal(activities.length, 1);
});
