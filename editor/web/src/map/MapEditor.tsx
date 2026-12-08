import { useCallback, useEffect, useMemo, useState } from 'react';
import { Box, Check, Copy, Eraser, Eye, EyeOff, Grid3X3, PaintBucket, Pencil, Pipette, Redo2, Square, Undo2 } from 'lucide-react';
import type { EditorLocale } from '@hha2d/shared';
import MapCanvas from './MapCanvas';
import { applyBrush, applyStroke, autotile, capturePrefab, commitHistory, EMPTY_HISTORY, inspectMap, MAP_LAYER_NAMES, readTile, redoHistory, SIMPLE_TILES, undoHistory, type MapBrush, type MapHistory, type TileCell, type TilePoint } from './mapModel';

const labels = {
  en: { single: 'Pencil', rectangle: 'Rectangle', flood: 'Flood fill', eraser: 'Eraser', picker: 'Eyedropper', prefab: 'Prefab', layers: 'Layers', palette: 'Tile palette', properties: 'Tile properties', selected: 'Selected tile', none: 'Click a tile to inspect it.', capture: 'Capture prefab', captured: 'Prefab captured from all layers', undo: 'Undo', redo: 'Redo', grid: 'Grid', chunks: 'Chunks', id: 'Tile ID', mask: 'Collision mask', auto4: 'Autotile 4', auto8: 'Autotile 8', visible: 'Visible', hidden: 'Hidden', simple: 'Lantern Run · compact map', layered: 'Editor schema 1 · five layers', changes: 'changes', noHistory: 'No edit history yet', history: 'History', mapValid: 'Schema valid' },
  pl: { single: 'Ołówek', rectangle: 'Prostokąt', flood: 'Wypełnienie', eraser: 'Gumka', picker: 'Pipeta', prefab: 'Prefab', layers: 'Warstwy', palette: 'Paleta kafli', properties: 'Właściwości kafla', selected: 'Zaznaczony kafel', none: 'Kliknij kafel, aby go zbadać.', capture: 'Przechwyć prefab', captured: 'Prefab przechwycony ze wszystkich warstw', undo: 'Cofnij', redo: 'Ponów', grid: 'Siatka', chunks: 'Chunki', id: 'ID kafla', mask: 'Maska kolizji', auto4: 'Autotiling 4', auto8: 'Autotiling 8', visible: 'Widoczna', hidden: 'Ukryta', simple: 'Lantern Run · mapa kompaktowa', layered: 'Schemat edytora 1 · pięć warstw', changes: 'zmian', noHistory: 'Brak historii edycji', history: 'Historia', mapValid: 'Schemat poprawny' },
};
const brushIcons = { single: Pencil, rectangle: Square, flood: PaintBucket, eraser: Eraser, picker: Pipette, prefab: Box };
const tileNames = {
  en: ['Empty', 'Solid', 'One-way', 'Slope left', 'Slope right', 'Sight blocker', 'Water', 'Hazard'],
  pl: ['Pusty', 'Pełny', 'Jednokierunkowy', 'Skos lewy', 'Skos prawy', 'Blokada widoku', 'Woda', 'Pułapka'],
};

interface Props { data: unknown; path: string; locale: EditorLocale; highlight?: string; onChange: (data: unknown) => void; onNotice: (message: string) => void }
export default function MapEditor({ data, locale, highlight, onChange, onNotice }: Props) {
  const t = labels[locale]; const info = useMemo(() => inspectMap(data), [data]);
  const [brush, setBrush] = useState<MapBrush>('single'); const [layer, setLayer] = useState(0);
  const [tile, setTile] = useState<TileCell>(SIMPLE_TILES[1]); const [selected, setSelected] = useState<TilePoint>();
  const [visibleLayers, setVisibleLayers] = useState([true, true, true, true, true]);
  const [showGrid, setShowGrid] = useState(true); const [showChunks, setShowChunks] = useState(false);
  const [history, setHistory] = useState<MapHistory>(EMPTY_HISTORY); const [prefab, setPrefab] = useState<TileCell[]>();
  const [lastChanged, setLastChanged] = useState(0);

  const commit = useCallback((next: unknown, changed: number, label: string) => {
    if (!changed) return;
    setHistory((current) => commitHistory(current, data, next, label)); onChange(next); setLastChanged(changed);
  }, [data, onChange]);
  const stroke = (points: TilePoint[]) => {
    const result = applyStroke(data, points, layer, tile, brush === 'eraser'); commit(result.data, result.changed, t[brush]);
  };
  const rectangle = (start: TilePoint, end: TilePoint) => {
    const result = applyBrush(data, brush === 'eraser' ? 'eraser' : 'rectangle', layer, start, end, tile, prefab); commit(result.data, result.changed, t.rectangle);
  };
  const clickTile = (p: TilePoint) => {
    if (brush === 'picker') { setTile(readTile(data, layer, p.x, p.y)); setBrush('single'); return; }
    const result = applyBrush(data, brush, layer, p, p, tile, prefab); commit(result.data, result.changed, t[brush]);
  };
  const undo = useCallback(() => {
    setHistory((current) => { const result = undoHistory(current, data); if (result.history.past.length !== current.past.length) onChange(result.data); return result.history; });
  }, [data, onChange]);
  const redo = useCallback(() => {
    setHistory((current) => { const result = redoHistory(current, data); if (result.history.future.length !== current.future.length) onChange(result.data); return result.history; });
  }, [data, onChange]);

  useEffect(() => {
    const key = (event: KeyboardEvent) => {
      const target = event.target as HTMLElement; if (['INPUT', 'TEXTAREA', 'SELECT'].includes(target.tagName)) return;
      if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'z') { event.preventDefault(); if (event.shiftKey) redo(); else undo(); return; }
      if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'y') { event.preventDefault(); redo(); return; }
      const shortcuts: Record<string, MapBrush> = { b: 'single', r: 'rectangle', f: 'flood', e: 'eraser', i: 'picker', p: 'prefab' };
      if (shortcuts[event.key.toLowerCase()]) setBrush(shortcuts[event.key.toLowerCase()]);
      if (event.key.toLowerCase() === 'g') setShowGrid((value) => !value);
    };
    window.addEventListener('keydown', key); return () => window.removeEventListener('keydown', key);
  }, [undo, redo]);

  const selectedTile = selected ? readTile(data, layer, selected.x, selected.y) : undefined;
  return <div className="map-editor">
    <div className="map-tools" role="toolbar" aria-label="Map tools">
      <div className="brush-group">{(Object.keys(brushIcons) as MapBrush[]).map((id) => { const Icon = brushIcons[id]; return <button key={id} className={brush === id ? 'active' : ''} onClick={() => setBrush(id)} title={`${t[id]} (${{ single: 'B', rectangle: 'R', flood: 'F', eraser: 'E', picker: 'I', prefab: 'P' }[id]})`} aria-label={t[id]} aria-pressed={brush === id}><Icon size={16} /><span>{t[id]}</span></button>; })}</div>
      <div className="history-group"><button onClick={undo} disabled={!history.past.length} title={`${t.undo} · Ctrl+Z`}><Undo2 size={16} /><span>{t.undo}</span></button><button onClick={redo} disabled={!history.future.length} title={`${t.redo} · Ctrl+Shift+Z`}><Redo2 size={16} /></button></div>
      <div className="view-group"><button className={showGrid ? 'active' : ''} onClick={() => setShowGrid(!showGrid)} aria-pressed={showGrid} title="G"><Grid3X3 size={16} /><span>{t.grid}</span></button><button className={showChunks ? 'active' : ''} onClick={() => setShowChunks(!showChunks)} aria-pressed={showChunks}>{t.chunks}</button></div>
    </div>
    <div className="map-workspace">
      <section className="map-canvas-section">
        <div className="map-statusbar"><span className="map-valid"><Check size={12} />{t.mapValid}</span><span>{t[info.kind]}</span><span>{info.width} × {info.height} · chunk {info.chunkSize}</span>{lastChanged > 0 && <span>{lastChanged} {t.changes}</span>}</div>
        <MapCanvas data={data} info={info} layer={layer} visibleLayers={visibleLayers} brush={brush} tile={tile} showGrid={showGrid} showChunks={showChunks} selected={selected} highlight={highlight}
          onStroke={stroke} onRectangle={rectangle} onClickTile={clickTile} onSelect={setSelected} />
      </section>
      <aside className="map-inspector">
        <section className="map-section"><h3>{t.layers}</h3><div className="layer-list">{(info.kind === 'simple' ? [0] : [0, 1, 2, 3, 4]).map((id) => <div key={id} className={`layer-row ${layer === id ? 'active' : ''}`}><button className="layer-select" onClick={() => setLayer(id)}><span className={`layer-color layer-${id}`} />{info.kind === 'simple' ? 'tiles' : MAP_LAYER_NAMES[id]}</button><button className="layer-eye" onClick={() => setVisibleLayers((current) => current.map((value, index) => index === id ? !value : value))} aria-label={`${visibleLayers[id] ? t.visible : t.hidden}: ${MAP_LAYER_NAMES[id]}`} title={visibleLayers[id] ? t.visible : t.hidden}>{visibleLayers[id] ? <Eye size={14} /> : <EyeOff size={14} />}</button></div>)}</div></section>
        <section className="map-section"><h3>{t.palette}</h3><div className="tile-palette">{SIMPLE_TILES.map((entry) => <button key={entry.id} className={tile.id === entry.id ? 'active' : ''} onClick={() => setTile(entry)} title={tileNames[locale][entry.id]}><i className={`tile-swatch tile-${entry.id}`} /><span>{entry.id}</span></button>)}</div><div className="palette-name">{tileNames[locale][tile.id] ?? `Tile ${tile.id}`}</div></section>
        <section className="map-section"><h3>{t.properties}</h3><div className="property-grid"><label>{t.id}<input type="number" min="0" max={info.kind === 'simple' ? 7 : 4294967295} value={tile.id} onChange={(e) => setTile({ ...tile, id: Math.max(0, Number(e.target.value)) })} /></label><label>{t.mask}<input type="number" min="0" max="65535" disabled={info.kind === 'simple'} value={info.kind === 'simple' ? SIMPLE_TILES[tile.id]?.mask ?? 0 : tile.mask} onChange={(e) => setTile({ ...tile, mask: Math.max(0, Math.min(65535, Number(e.target.value))) })} /></label></div></section>
        <section className="map-section selection-section"><h3>{t.selected}</h3>{selected && selectedTile ? <><div className="selection-position"><span>X {selected.x}</span><span>Y {selected.y}</span></div><div className="selection-data">ID {selectedTile.id} · mask {selectedTile.mask}<br />{t.auto4}: {autotile(data, layer, selected.x, selected.y)} · {t.auto8}: {autotile(data, layer, selected.x, selected.y, true)}</div><button className="prefab-capture" onClick={() => { setPrefab(capturePrefab(data, selected)); setBrush('prefab'); onNotice(t.captured); }}><Copy size={14} />{t.capture}</button></> : <p>{t.none}</p>}</section>
        <section className="map-section map-history"><h3>{t.history}</h3>{history.past.length ? <><span>{history.past.at(-1)?.label}</span><small>{history.past.length} / 50</small></> : <p>{t.noHistory}</p>}</section>
      </aside>
    </div>
  </div>;
}
