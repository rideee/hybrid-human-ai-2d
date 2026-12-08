import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import { createTileReader, type MapBrush, type MapInfo, type TileCell, type TilePoint } from './mapModel';

interface MapCanvasProps {
  data: unknown; info: MapInfo; layer: number; visibleLayers: boolean[]; brush: MapBrush; tile: TileCell;
  showGrid: boolean; showChunks: boolean; highlight?: string; selected?: TilePoint;
  onStroke: (points: TilePoint[]) => void; onRectangle: (start: TilePoint, end: TilePoint) => void;
  onClickTile: (point: TilePoint) => void; onSelect: (point: TilePoint) => void;
}
interface View { x: number; y: number; zoom: number }
const COLORS = ['#172128', '#9a653f', '#668b9a', '#b08752', '#b08752', '#745e92', '#397e91', '#c45249'];
const LAYER_TINTS = ['#ffffff', '#e8a45f', '#6c9db1', '#d8bd64', '#9c82bd'];

function drawTile(ctx: CanvasRenderingContext2D, x: number, y: number, size: number, tile: TileCell, layer: number, simple: boolean) {
  if (!tile.id) return;
  const color = simple ? COLORS[tile.id] : LAYER_TINTS[layer];
  ctx.fillStyle = color; ctx.globalAlpha = layer === 0 ? 1 : 0.76;
  ctx.fillRect(x + 1, y + 1, size - 2, size - 2);
  ctx.globalAlpha = 1;
  const unit = Math.max(1, size / 16);
  if (tile.id === 1 || (!simple && tile.mask & 1)) {
    ctx.fillStyle = '#c18a54'; ctx.fillRect(x + 1, y + 1, size - 2, Math.max(2, unit * 3));
    ctx.fillStyle = '#5b3c2e';
    for (let row = 0; row < 3; row++) for (let col = 0; col < 2; col++) ctx.fillRect(x + (3 + col * 8 + (row % 2) * 3) * unit, y + (6 + row * 3) * unit, unit * 4, Math.max(1, unit));
  } else if (tile.id === 2 || tile.mask & 2) {
    ctx.fillStyle = '#b8d7dc'; ctx.fillRect(x + 1, y + size * 0.3, size - 2, Math.max(2, size * 0.18));
  } else if (tile.id === 6 || tile.mask & 32) {
    ctx.strokeStyle = '#8ed1d6'; ctx.lineWidth = Math.max(1, unit); ctx.beginPath();
    ctx.moveTo(x + 2, y + size * 0.45); ctx.quadraticCurveTo(x + size * 0.35, y + size * 0.2, x + size * 0.6, y + size * 0.45); ctx.quadraticCurveTo(x + size * 0.8, y + size * 0.65, x + size - 2, y + size * 0.4); ctx.stroke();
  } else if (tile.id === 7 || tile.mask & 64) {
    ctx.fillStyle = '#f08a64'; ctx.beginPath(); ctx.moveTo(x + 2, y + size - 2); ctx.lineTo(x + size * 0.32, y + 3); ctx.lineTo(x + size * 0.58, y + size - 2); ctx.lineTo(x + size * 0.8, y + size * 0.35); ctx.lineTo(x + size - 2, y + size - 2); ctx.fill();
  } else if (tile.id === 3 || tile.id === 4 || tile.mask & 12) {
    ctx.fillStyle = '#d0aa70'; ctx.beginPath(); ctx.moveTo(x + 1, y + size - 1); ctx.lineTo(x + size - 1, y + (tile.id === 3 ? 1 : size - 1)); ctx.lineTo(x + size - 1, y + 1); ctx.fill();
  } else if (tile.id === 5 || tile.mask & 16) {
    ctx.strokeStyle = '#c2a9dc'; ctx.lineWidth = Math.max(1, unit); ctx.strokeRect(x + size * 0.22, y + size * 0.22, size * 0.56, size * 0.56);
  }
}

export default function MapCanvas(props: MapCanvasProps) {
  const { data, info, layer, visibleLayers, brush, tile, showGrid, showChunks, highlight, selected } = props;
  const canvasRef = useRef<HTMLCanvasElement>(null); const frameRef = useRef<HTMLDivElement>(null);
  const [view, setView] = useState<View>(() => {
    const match = highlight ? /^(\d+),(\d+)$/.exec(highlight) : undefined;
    return match ? { x: 400 - (Number(match[1]) + .5) * 32, y: 300 - (Number(match[2]) + .5) * 32, zoom: 32 } : { x: 24, y: 24, zoom: 32 };
  });
  const [hover, setHover] = useState<TilePoint>(); const [size, setSize] = useState({ width: 800, height: 600 });
  const drag = useRef<{ button: number; startClient: TilePoint; startView: View; startTile: TilePoint; lastTile: TilePoint; points: TilePoint[] } | undefined>(undefined);
  const [rectPreview, setRectPreview] = useState<{ start: TilePoint; end: TilePoint }>();
  const zoom = view.zoom;
  const getTile = useMemo(() => createTileReader(data), [data]);

  useEffect(() => {
    const frame = frameRef.current; if (!frame) return;
    const observer = new ResizeObserver(([entry]) => setSize({ width: entry.contentRect.width, height: entry.contentRect.height }));
    observer.observe(frame); return () => observer.disconnect();
  }, []);
  const highlightPoint = useMemo(() => {
    const match = highlight ? /^(\d+),(\d+)$/.exec(highlight) : undefined;
    return match ? { x: Number(match[1]), y: Number(match[2]) } : undefined;
  }, [highlight]);

  const toTile = useCallback((clientX: number, clientY: number): TilePoint => {
    const rect = canvasRef.current!.getBoundingClientRect();
    return { x: Math.floor((clientX - rect.left - view.x) / view.zoom), y: Math.floor((clientY - rect.top - view.y) / view.zoom) };
  }, [view]);
  const inBounds = useCallback((p: TilePoint) => p.x >= 0 && p.y >= 0 && p.x < info.width && p.y < info.height, [info.width, info.height]);

  useEffect(() => {
    const canvas = canvasRef.current; if (!canvas) return;
    const ratio = window.devicePixelRatio || 1; canvas.width = Math.round(size.width * ratio); canvas.height = Math.round(size.height * ratio);
    const ctx = canvas.getContext('2d'); if (!ctx) return; ctx.scale(ratio, ratio);
    ctx.fillStyle = '#10181e'; ctx.fillRect(0, 0, size.width, size.height);
    ctx.save(); ctx.translate(view.x, view.y);
    ctx.fillStyle = '#1b272e'; ctx.fillRect(0, 0, info.width * zoom, info.height * zoom);
    const minX = Math.max(0, Math.floor(-view.x / zoom) - 1); const maxX = Math.min(info.width - 1, Math.ceil((size.width - view.x) / zoom));
    const minY = Math.max(0, Math.floor(-view.y / zoom) - 1); const maxY = Math.min(info.height - 1, Math.ceil((size.height - view.y) / zoom));
    const layers = info.kind === 'simple' ? [0] : [0, 1, 2, 3, 4];
    for (const current of layers) {
      if (!visibleLayers[current]) continue;
      for (let y = minY; y <= maxY; y++) for (let x = minX; x <= maxX; x++) drawTile(ctx, x * zoom, y * zoom, zoom, getTile(current, x, y), current, info.kind === 'simple');
    }
    if (showGrid && zoom >= 10) {
      ctx.strokeStyle = 'rgba(147, 169, 179, .12)'; ctx.lineWidth = 1; ctx.beginPath();
      for (let x = minX; x <= maxX + 1; x++) { ctx.moveTo(x * zoom + .5, minY * zoom); ctx.lineTo(x * zoom + .5, (maxY + 1) * zoom); }
      for (let y = minY; y <= maxY + 1; y++) { ctx.moveTo(minX * zoom, y * zoom + .5); ctx.lineTo((maxX + 1) * zoom, y * zoom + .5); } ctx.stroke();
    }
    if (showChunks) {
      ctx.strokeStyle = 'rgba(232, 164, 95, .32)'; ctx.lineWidth = 1; ctx.setLineDash([5, 5]); ctx.beginPath();
      for (let x = info.chunkSize; x < info.width; x += info.chunkSize) { ctx.moveTo(x * zoom, 0); ctx.lineTo(x * zoom, info.height * zoom); }
      for (let y = info.chunkSize; y < info.height; y += info.chunkSize) { ctx.moveTo(0, y * zoom); ctx.lineTo(info.width * zoom, y * zoom); } ctx.stroke(); ctx.setLineDash([]);
    }
    const marker = (p: TilePoint | undefined, color: string, label: string) => {
      if (!p) return; const x = p.x * zoom; const y = p.y * zoom;
      ctx.strokeStyle = color; ctx.lineWidth = 2; ctx.strokeRect(x + 3, y + 3, zoom - 6, zoom - 6);
      if (zoom >= 18) { ctx.fillStyle = color; ctx.font = 'bold 9px sans-serif'; ctx.fillText(label, x + 4, y - 5); }
    };
    marker(info.start, '#7bd6a0', 'START'); marker(info.exit, '#edb866', 'EXIT');
    if (highlightPoint) { ctx.strokeStyle = '#f5d07e'; ctx.lineWidth = 3; ctx.strokeRect(highlightPoint.x * zoom - 4, highlightPoint.y * zoom - 4, zoom + 8, zoom + 8); }
    if (selected) { ctx.strokeStyle = '#f3a85f'; ctx.lineWidth = 2; ctx.strokeRect(selected.x * zoom + 1, selected.y * zoom + 1, zoom - 2, zoom - 2); }
    if (rectPreview) {
      const x = Math.min(rectPreview.start.x, rectPreview.end.x) * zoom; const y = Math.min(rectPreview.start.y, rectPreview.end.y) * zoom;
      const w = (Math.abs(rectPreview.end.x - rectPreview.start.x) + 1) * zoom; const h = (Math.abs(rectPreview.end.y - rectPreview.start.y) + 1) * zoom;
      ctx.fillStyle = 'rgba(232,164,95,.2)'; ctx.fillRect(x, y, w, h); ctx.strokeStyle = '#f3a85f'; ctx.strokeRect(x + 1, y + 1, w - 2, h - 2);
    } else if (hover && inBounds(hover) && brush !== 'picker') {
      ctx.globalAlpha = .55; drawTile(ctx, hover.x * zoom, hover.y * zoom, zoom, brush === 'eraser' ? { id: 0, mask: 0 } : tile, layer, info.kind === 'simple'); ctx.globalAlpha = 1;
      ctx.strokeStyle = '#f0d4af'; ctx.lineWidth = 1; ctx.strokeRect(hover.x * zoom + .5, hover.y * zoom + .5, zoom - 1, zoom - 1);
    }
    ctx.restore();
  }, [data, getTile, info, layer, visibleLayers, brush, tile, showGrid, showChunks, selected, view, zoom, size, hover, rectPreview, highlightPoint, inBounds]);

  const pointerDown = (event: React.PointerEvent<HTMLCanvasElement>) => {
    event.currentTarget.setPointerCapture(event.pointerId);
    const p = toTile(event.clientX, event.clientY);
    drag.current = { button: event.button, startClient: { x: event.clientX, y: event.clientY }, startView: view, startTile: p, lastTile: p, points: [p] };
    if (event.button === 0 && inBounds(p)) {
      props.onSelect(p);
      if (brush === 'rectangle') setRectPreview({ start: p, end: p });
    }
  };
  const pointerMove = (event: React.PointerEvent<HTMLCanvasElement>) => {
    const p = toTile(event.clientX, event.clientY); setHover(p);
    const current = drag.current; if (!current) return;
    if (current.button === 1 || current.button === 2 || event.shiftKey) {
      setView({ ...current.startView, x: current.startView.x + event.clientX - current.startClient.x, y: current.startView.y + event.clientY - current.startClient.y }); return;
    }
    if (current.button !== 0 || !inBounds(p)) return;
    if (brush === 'rectangle') setRectPreview({ start: current.startTile, end: p });
    else if (brush === 'single' || brush === 'eraser') {
      if (p.x !== current.lastTile.x || p.y !== current.lastTile.y) { current.points.push(p); current.lastTile = p; }
    }
  };
  const pointerUp = (event: React.PointerEvent<HTMLCanvasElement>) => {
    const current = drag.current; drag.current = undefined;
    if (!current || current.button !== 0) return;
    const p = toTile(event.clientX, event.clientY);
    if (brush === 'rectangle' && inBounds(current.startTile) && inBounds(p)) props.onRectangle(current.startTile, p);
    else if ((brush === 'single' || brush === 'eraser') && inBounds(current.startTile)) props.onStroke([current.startTile, ...current.points]);
    else if (!['single', 'eraser', 'rectangle'].includes(brush) && inBounds(p)) props.onClickTile(p);
    setRectPreview(undefined);
  };
  const wheel = (event: React.WheelEvent<HTMLCanvasElement>) => {
    event.preventDefault(); const rect = event.currentTarget.getBoundingClientRect(); const px = event.clientX - rect.left; const py = event.clientY - rect.top;
    const nextZoom = Math.max(4, Math.min(96, view.zoom * (event.deltaY < 0 ? 1.2 : 1 / 1.2)));
    const worldX = (px - view.x) / view.zoom; const worldY = (py - view.y) / view.zoom;
    setView({ zoom: nextZoom, x: px - worldX * nextZoom, y: py - worldY * nextZoom });
  };

  return <div className="map-frame" ref={frameRef}>
    <canvas ref={canvasRef} style={{ width: size.width, height: size.height }} aria-label="Interactive tile map canvas" tabIndex={0}
      onPointerDown={pointerDown} onPointerMove={pointerMove} onPointerUp={pointerUp} onPointerCancel={() => { drag.current = undefined; setRectPreview(undefined); }}
      onPointerLeave={() => setHover(undefined)} onWheel={wheel} onContextMenu={(e) => e.preventDefault()} />
    <div className="canvas-coordinates">{hover && inBounds(hover) ? `X ${hover.x} · Y ${hover.y}` : `${info.width} × ${info.height}`}<span>{Math.round(zoom / 32 * 100)}%</span></div>
    <div className="canvas-help">Shift / RMB: pan · Wheel: zoom</div>
  </div>;
}
