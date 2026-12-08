export const MAP_LAYER_NAMES = ['ground', 'props', 'collision_navigation', 'triggers', 'overhead'] as const;
export type MapLayerName = typeof MAP_LAYER_NAMES[number];
export type MapBrush = 'single' | 'rectangle' | 'flood' | 'eraser' | 'picker' | 'prefab';
export interface TilePoint { x: number; y: number }
export interface TileCell { id: number; mask: number }
export interface MapInfo {
  kind: 'simple' | 'layered';
  width: number;
  height: number;
  chunkSize: number;
  start?: TilePoint;
  exit?: TilePoint;
}
export interface HistoryEntry { before: unknown; after: unknown; label: string }
export interface MapHistory { past: HistoryEntry[]; future: HistoryEntry[] }

export const EMPTY_HISTORY: MapHistory = { past: [], future: [] };
export const EMPTY_TILE: TileCell = { id: 0, mask: 0 };
export const SIMPLE_TILES: TileCell[] = [
  { id: 0, mask: 0 }, { id: 1, mask: 1 }, { id: 2, mask: 2 }, { id: 3, mask: 4 },
  { id: 4, mask: 8 }, { id: 5, mask: 16 }, { id: 6, mask: 32 }, { id: 7, mask: 64 },
];
const SIMPLE_MASKS = [0, 1, 2, 4, 8, 16, 32, 64];

function record(value: unknown): Record<string, unknown> {
  if (typeof value !== 'object' || value === null || Array.isArray(value)) throw new Error('Map root must be an object.');
  return value as Record<string, unknown>;
}
function dimension(value: unknown, name: string): number {
  if (!Number.isInteger(value) || Number(value) <= 0) throw new Error(`Map ${name} must be a positive integer.`);
  return Number(value);
}
function point(value: unknown): TilePoint | undefined {
  if (value === undefined) return undefined;
  const p = record(value);
  if (!Number.isInteger(p.x) || !Number.isInteger(p.y)) throw new Error('Map points must use integer coordinates.');
  return { x: Number(p.x), y: Number(p.y) };
}

export function inspectMap(input: unknown): MapInfo {
  const root = record(input);
  const width = dimension(root.width, 'width');
  const height = dimension(root.height, 'height');
  const chunkSize = dimension(root.chunk_size, 'chunk_size');
  if (width * height > 4_000_000) throw new Error('Map exceeds the 4 million tile safety limit.');
  const start = point(root.start); const exit = point(root.exit);
  if (Array.isArray(root.tiles)) {
    if (root.tiles.length !== width * height || root.tiles.some((id) => !Number.isInteger(id) || Number(id) < 0 || Number(id) > 7)) throw new Error('Simple map tiles must contain width × height IDs from 0 to 7.');
    if (!start || !exit) throw new Error('Simple maps require start and exit points.');
    return { kind: 'simple', width, height, chunkSize, start, exit };
  }
  if (!Array.isArray(root.layers) || root.schema_version !== 1 || root.layers.length !== 5) throw new Error('Expected a simple tile map or a schema 1 five-layer editor map.');
  root.layers.forEach((layer, index) => {
    const entry = record(layer);
    if (entry.name !== MAP_LAYER_NAMES[index] || !Array.isArray(entry.tiles) || entry.tiles.length !== width * height) throw new Error(`Invalid layer ${MAP_LAYER_NAMES[index]}.`);
    entry.tiles.forEach((value) => {
      const tile = record(value);
      if (!Number.isInteger(tile.id) || Number(tile.id) < 0 || !Number.isInteger(tile.mask) || Number(tile.mask) < 0 || Number(tile.mask) > 65535) throw new Error('Layered tiles require valid unsigned id and mask values.');
    });
  });
  return { kind: 'layered', width, height, chunkSize, start, exit };
}

export function createTileReader(input: unknown): (layer: number, x: number, y: number) => TileCell {
  const info = inspectMap(input); const root = record(input);
  const simpleTiles = info.kind === 'simple' ? root.tiles as number[] : undefined;
  const layers = info.kind === 'layered' ? root.layers as Record<string, unknown>[] : undefined;
  return (layer, x, y) => {
    if (x < 0 || y < 0 || x >= info.width || y >= info.height) return EMPTY_TILE;
    if (simpleTiles) { const id = simpleTiles[y * info.width + x]; return { id, mask: SIMPLE_MASKS[id] }; }
    const value = record((layers![layer].tiles as unknown[])[y * info.width + x]);
    return { id: Number(value.id), mask: Number(value.mask) };
  };
}

export function readTile(input: unknown, layer: number, x: number, y: number): TileCell {
  return createTileReader(input)(layer, x, y);
}

export function sameTile(a: TileCell, b: TileCell): boolean { return a.id === b.id && a.mask === b.mask; }
function replacement(info: MapInfo, tile: TileCell): TileCell {
  if (info.kind !== 'simple') return { ...tile };
  const id = Math.max(0, Math.min(7, Math.round(tile.id)));
  return { id, mask: SIMPLE_MASKS[id] };
}

function applyChanges(input: unknown, layer: number, changes: Map<number, TileCell>): unknown {
  if (changes.size === 0) return input;
  const info = inspectMap(input);
  const root = structuredClone(record(input));
  if (info.kind === 'simple') {
    const tiles = root.tiles as number[];
    changes.forEach((tile, index) => { tiles[index] = tile.id; });
  } else {
    const tiles = (root.layers as Record<string, unknown>[])[layer].tiles as TileCell[];
    changes.forEach((tile, index) => { tiles[index] = { id: tile.id, mask: tile.mask }; });
  }
  return root;
}

export interface BrushResult { data: unknown; changed: number }
export function applyBrush(input: unknown, brush: Exclude<MapBrush, 'picker'>, layer: number, start: TilePoint, end: TilePoint, tile: TileCell, prefab?: TileCell[]): BrushResult {
  const info = inspectMap(input);
  if (start.x < 0 || start.y < 0 || start.x >= info.width || start.y >= info.height) throw new Error('Brush start is outside the map.');
  const target = replacement(info, brush === 'eraser' ? EMPTY_TILE : tile);
  const get = createTileReader(input);
  const changes = new Map<number, TileCell>();
  const set = (x: number, y: number, value = target) => {
    if (x < 0 || y < 0 || x >= info.width || y >= info.height) return;
    const index = y * info.width + x; const next = replacement(info, value);
    if (!sameTile(get(layer, x, y), next)) changes.set(index, next);
  };
  if (brush === 'rectangle') {
    const minX = Math.max(0, Math.min(start.x, end.x)); const maxX = Math.min(info.width - 1, Math.max(start.x, end.x));
    const minY = Math.max(0, Math.min(start.y, end.y)); const maxY = Math.min(info.height - 1, Math.max(start.y, end.y));
    for (let y = minY; y <= maxY; y++) for (let x = minX; x <= maxX; x++) set(x, y);
  } else if (brush === 'flood') {
    const origin = get(layer, start.x, start.y);
    if (sameTile(origin, target)) return { data: input, changed: 0 };
    const queue = [start]; const visited = new Uint8Array(info.width * info.height); visited[start.y * info.width + start.x] = 1;
    for (let head = 0; head < queue.length; head++) {
      const p = queue[head]; set(p.x, p.y);
      for (const [dx, dy] of [[0, -1], [-1, 0], [1, 0], [0, 1]]) {
        const x = p.x + dx; const y = p.y + dy;
        if (x < 0 || y < 0 || x >= info.width || y >= info.height) continue;
        const index = y * info.width + x;
        if (!visited[index] && sameTile(get(layer, x, y), origin)) { visited[index] = 1; queue.push({ x, y }); }
      }
    }
  } else if (brush === 'prefab') {
    if (!prefab || prefab.length !== 5) throw new Error('Capture a five-layer prefab before painting.');
    if (info.kind === 'simple') set(start.x, start.y, prefab[0]);
    else {
      let next = input;
      for (let i = 0; i < 5; i++) {
        const current = readTile(next, i, start.x, start.y);
        if (!sameTile(current, replacement(info, prefab[i]))) next = applyChanges(next, i, new Map([[start.y * info.width + start.x, prefab[i]]]));
      }
      return { data: next, changed: next === input ? 0 : 1 };
    }
  } else set(start.x, start.y);
  return { data: applyChanges(input, layer, changes), changed: changes.size };
}

export function applyStroke(input: unknown, points: TilePoint[], layer: number, tile: TileCell, erase: boolean): BrushResult {
  let data = input; let changed = 0;
  const visited = new Set<string>();
  const brush = erase ? 'eraser' : 'single';
  for (let segment = 1; segment < points.length; segment++) {
    const a = points[segment - 1]; const b = points[segment];
    const steps = Math.max(Math.abs(b.x - a.x), Math.abs(b.y - a.y), 1);
    for (let step = 0; step <= steps; step++) {
      const p = { x: Math.round(a.x + (b.x - a.x) * step / steps), y: Math.round(a.y + (b.y - a.y) * step / steps) };
      const key = `${p.x},${p.y}`; if (visited.has(key)) continue; visited.add(key);
      const result = applyBrush(data, brush, layer, p, p, tile); data = result.data; changed += result.changed;
    }
  }
  return { data, changed };
}

export function capturePrefab(input: unknown, p: TilePoint): TileCell[] {
  return MAP_LAYER_NAMES.map((_, layer) => readTile(input, layer, p.x, p.y));
}

export function autotile(input: unknown, layer: number, x: number, y: number, eight = false): number {
  const base = readTile(input, layer, x, y); if (!base.id) return 0;
  const same = (dx: number, dy: number) => sameTile(base, readTile(input, layer, x + dx, y + dy));
  let mask = (same(0, -1) ? 1 : 0) | (same(1, 0) ? 2 : 0) | (same(0, 1) ? 4 : 0) | (same(-1, 0) ? 8 : 0);
  if (eight) mask |= (same(1, -1) ? 16 : 0) | (same(1, 1) ? 32 : 0) | (same(-1, 1) ? 64 : 0) | (same(-1, -1) ? 128 : 0);
  return mask;
}

export function commitHistory(history: MapHistory, before: unknown, after: unknown, label: string): MapHistory {
  if (before === after || JSON.stringify(before) === JSON.stringify(after)) return history;
  return { past: [...history.past.slice(-49), { before: structuredClone(before), after: structuredClone(after), label }], future: [] };
}
export function undoHistory(history: MapHistory, current: unknown): { history: MapHistory; data: unknown } {
  const entry = history.past.at(-1); if (!entry) return { history, data: current };
  return { history: { past: history.past.slice(0, -1), future: [entry, ...history.future] }, data: structuredClone(entry.before) };
}
export function redoHistory(history: MapHistory, current: unknown): { history: MapHistory; data: unknown } {
  const entry = history.future[0]; if (!entry) return { history, data: current };
  return { history: { past: [...history.past, entry], future: history.future.slice(1) }, data: structuredClone(entry.after) };
}
