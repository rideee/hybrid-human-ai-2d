import assert from 'node:assert/strict';
import test from 'node:test';
import { applyBrush, applyStroke, autotile, capturePrefab, commitHistory, EMPTY_HISTORY, inspectMap, readTile, redoHistory, undoHistory } from '../src/map/mapModel.js';

function simple(width = 8, height = 6) {
  return { width, height, chunk_size: 4, start: { x: 0, y: 0 }, exit: { x: width - 1, y: height - 1 }, tiles: Array(width * height).fill(0), custom: { retained: true } };
}
function layered(width = 4, height = 3) {
  return { schema_version: 1, width, height, chunk_size: 4, layers: ['ground', 'props', 'collision_navigation', 'triggers', 'overhead'].map((name) => ({ name, tiles: Array.from({ length: width * height }, () => ({ id: 0, mask: 0 })) })) };
}

test('Lantern Run compact map validates and preserves unrelated fields', () => {
  const map = simple(); const result = applyBrush(map, 'single', 0, { x: 2, y: 2 }, { x: 2, y: 2 }, { id: 1, mask: 99 });
  assert.equal(inspectMap(result.data).kind, 'simple'); assert.equal(readTile(result.data, 0, 2, 2).mask, 1);
  assert.deepEqual((result.data as ReturnType<typeof simple>).custom, { retained: true }); assert.equal(map.tiles[18], 0);
});

test('rectangle is one deterministic operation with normalized bounds', () => {
  const result = applyBrush(simple(), 'rectangle', 0, { x: 4, y: 3 }, { x: 1, y: 1 }, { id: 2, mask: 0 });
  assert.equal(result.changed, 12); assert.equal(readTile(result.data, 0, 1, 1).id, 2); assert.equal(readTile(result.data, 0, 4, 3).id, 2);
  assert.equal(readTile(result.data, 0, 0, 0).id, 0); assert.deepEqual(result.data, applyBrush(simple(), 'rectangle', 0, { x: 1, y: 1 }, { x: 4, y: 3 }, { id: 2, mask: 0 }).data);
});

test('flood fill respects connected region boundaries', () => {
  const map = simple(5, 5); map.tiles[7] = 1; // Wall at (2,1) splits the top row.
  const result = applyBrush(map, 'flood', 0, { x: 0, y: 0 }, { x: 0, y: 0 }, { id: 6, mask: 0 });
  assert.equal(readTile(result.data, 0, 0, 0).id, 6); assert.equal(readTile(result.data, 0, 4, 4).id, 6);
  assert.equal(readTile(result.data, 0, 2, 1).id, 1); assert.equal(result.changed, 24);
});

test('stroke interpolation and eraser retain exact Undo/Redo document', () => {
  const original = simple(); const painted = applyStroke(original, [{ x: 0, y: 0 }, { x: 4, y: 2 }], 0, { id: 1, mask: 1 }, false);
  assert.equal(readTile(painted.data, 0, 2, 1).id, 1);
  let history = commitHistory(EMPTY_HISTORY, original, painted.data, 'stroke');
  const undone = undoHistory(history, painted.data); history = undone.history; assert.deepEqual(undone.data, original);
  const redone = redoHistory(history, undone.data); assert.deepEqual(redone.data, painted.data);
});

test('new command truncates redo branch', () => {
  const a = simple(); const b = applyBrush(a, 'single', 0, { x: 0, y: 0 }, { x: 0, y: 0 }, { id: 1, mask: 1 }).data;
  let history = commitHistory(EMPTY_HISTORY, a, b, 'a'); history = undoHistory(history, b).history;
  const c = applyBrush(a, 'single', 0, { x: 1, y: 0 }, { x: 1, y: 0 }, { id: 2, mask: 2 }).data;
  history = commitHistory(history, a, c, 'c'); assert.equal(history.future.length, 0); assert.equal(history.past.length, 1);
});

test('five-layer prefab captures and applies all layers as one command', () => {
  const original = layered(); let source = applyBrush(original, 'single', 1, { x: 1, y: 1 }, { x: 1, y: 1 }, { id: 9, mask: 3 }).data;
  source = applyBrush(source, 'single', 4, { x: 1, y: 1 }, { x: 1, y: 1 }, { id: 12, mask: 16 }).data;
  const prefab = capturePrefab(source, { x: 1, y: 1 }); const result = applyBrush(source, 'prefab', 0, { x: 3, y: 2 }, { x: 3, y: 2 }, { id: 0, mask: 0 }, prefab);
  assert.equal(readTile(result.data, 1, 3, 2).id, 9); assert.equal(readTile(result.data, 4, 3, 2).mask, 16);
  assert.equal(result.changed, 1);
});

test('autotile bits match the C neighbor contract', () => {
  let map = applyBrush(simple(), 'single', 0, { x: 2, y: 2 }, { x: 2, y: 2 }, { id: 1, mask: 1 }).data;
  for (const [x, y] of [[2, 1], [3, 2], [3, 3]]) map = applyBrush(map, 'single', 0, { x, y }, { x, y }, { id: 1, mask: 1 }).data;
  assert.equal(autotile(map, 0, 2, 2), 3); assert.equal(autotile(map, 0, 2, 2, true), 35);
});

test('large 512 × 512 map validates and rectangle remains bounded', () => {
  const map = simple(512, 512); const result = applyBrush(map, 'rectangle', 0, { x: 500, y: 500 }, { x: 511, y: 511 }, { id: 1, mask: 1 });
  assert.equal(result.changed, 144); assert.equal(inspectMap(result.data).width, 512); assert.equal(readTile(result.data, 0, 511, 511).id, 1);
});

test('invalid schemas are rejected instead of rendered', () => {
  assert.throws(() => inspectMap({ width: 2, height: 2, tiles: [0] }));
  assert.throws(() => inspectMap({ ...layered(), schema_version: 2 }));
});
