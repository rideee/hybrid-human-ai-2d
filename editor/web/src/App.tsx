import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import { Activity, Box, Braces, Check, ChevronRight, CircleAlert, Code2, FileJson, FolderGit2, Gamepad2, GitBranch, Languages, Layers3, Map, Map as MapIcon, PackageOpen, Play, RefreshCw, Save, Sparkles } from 'lucide-react';
import type { EditorDocument, EditorLocale, EditorToolId, ProjectInfo, ToolActivity } from '@hha2d/shared';
import { editorApi } from './lib/api';
import { toolNames, translator } from './i18n';
import MapEditor from './map/MapEditor';
import { inspectMap } from './map/mapModel';
import './App.css';

const tools = [
  { id: 'map' as const, icon: Map }, { id: 'scene' as const, icon: Layers3 },
  { id: 'inspector' as const, icon: Box }, { id: 'assets' as const, icon: PackageOpen },
  { id: 'gameplay' as const, icon: Gamepad2 }, { id: 'validation' as const, icon: Play },
];

export default function App() {
  const [locale, setLocale] = useState<EditorLocale>('pl');
  const t = translator(locale);
  const [project, setProject] = useState<ProjectInfo>();
  const [document, setDocument] = useState<EditorDocument>();
  const [pathInput, setPathInput] = useState('assets/platformer/maps/level01.json');
  const [viewMode, setViewMode] = useState<'visual' | 'json'>('visual');
  const [content, setContent] = useState('');
  const [dirty, setDirty] = useState(false);
  const [busy, setBusy] = useState(false);
  const [notice, setNotice] = useState('');
  const [error, setError] = useState('');
  const [connected, setConnected] = useState(false);
  const [activeTool, setActiveTool] = useState<EditorToolId>('map');
  const [task, setTask] = useState<ToolActivity>();
  const [activities, setActivities] = useState<ToolActivity[]>([]);
  const dirtyRef = useRef(dirty);
  dirtyRef.current = dirty;
  const mapData = useMemo(() => {
    try { const parsed = JSON.parse(content) as unknown; inspectMap(parsed); return parsed; }
    catch { return undefined; }
  }, [content]);

  const loadDocument = useCallback(async (path: string, force = false) => {
    if (!force && dirtyRef.current && path !== document?.path && !window.confirm(t('unsavedWarning'))) return;
    setBusy(true); setError(''); setNotice('');
    try {
      const loaded = await editorApi.document(path);
      setDocument(loaded); setPathInput(loaded.path); setContent(JSON.stringify(loaded.data, null, 2)); setDirty(false);
    } catch (cause) { setError(`${t('loadError')}: ${(cause as Error).message}`); }
    finally { setBusy(false); }
  }, [document?.path, t]);

  useEffect(() => {
    let active = true;
    let closeEvents: (() => void) | undefined;
    Promise.all([editorApi.project(), editorApi.activities()]).then(async ([info, history]) => {
      if (!active) return;
      setProject(info); setActivities(history); setTask(history[0]);
      await loadDocument(history[0]?.path ?? info.defaultDocument, true);
      if (history[0]) setActiveTool(history[0].tool);
      closeEvents = await editorApi.events((activity) => {
        if (!active) return;
        setTask(activity); setActivities((current) => [activity, ...current].slice(0, 50)); setActiveTool(activity.tool);
        if (!dirtyRef.current || activity.interrupt) void loadDocument(activity.path, true);
        else setNotice(t('unsavedWarning'));
      }, setConnected);
    }).catch((cause) => setError((cause as Error).message));
    return () => { active = false; closeEvents?.(); };
    // The effect intentionally runs once to establish the initial project/session connection.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const save = async () => {
    if (!document) return;
    let data: unknown;
    try { data = JSON.parse(content); }
    catch { setError(t('invalidJson')); return; }
    setBusy(true); setError(''); setNotice('');
    try {
      const saved = await editorApi.save(document.path, data, document.revision);
      setDocument({ path: saved.path, data: saved.data, revision: saved.revision }); setContent(JSON.stringify(saved.data, null, 2)); setDirty(false); setNotice(t('saveSuccess'));
    } catch (cause) {
      const saveError = cause as Error & { code?: string };
      setError(saveError.code === 'REVISION_CONFLICT' ? t('conflict') : saveError.message);
    } finally { setBusy(false); }
  };

  const openActivity = (activity: ToolActivity) => {
    setTask(activity); setActiveTool(activity.tool); void loadDocument(activity.path);
  };

  return <div className="editor-shell">
    <header className="topbar">
      <div className="brand"><div className="brand-mark"><Braces size={19} /></div><div><strong>Hybrid Human AI 2D</strong><span>{t('workspace')}</span></div></div>
      <div className="project-crumb"><FolderGit2 size={15} /><span>{project?.name ?? '...'}</span><ChevronRight size={13} /><span className="crumb-file">{document?.path ?? t('document')}</span></div>
      <div className="top-actions"><span className={`connection ${connected ? 'online' : ''}`}><i />{connected ? t('connected') : t('reconnecting')}</span><button className="language-button" onClick={() => setLocale(locale === 'pl' ? 'en' : 'pl')} aria-label="Switch interface language"><Languages size={16} /><span>{locale.toUpperCase()}</span></button></div>
    </header>

    <div className="workbench">
      <aside className="tool-rail" aria-label={t('tools')}>
        <div className="rail-label">{t('tools')}</div>
        {tools.map(({ id, icon: Icon }) => <button key={id} className={`rail-tool ${activeTool === id ? 'active' : ''}`} onClick={() => setActiveTool(id)} title={toolNames[id][locale]}><Icon size={19} /><span>{toolNames[id][locale]}</span>{activeTool === id && <ChevronRight size={13} />}</button>)}
        <div className="rail-bottom"><GitBranch size={15} /><span>main</span><small>{t('stage')}</small></div>
      </aside>

      <aside className="project-panel">
        <div className="panel-heading"><span>{t('project')}</span><span className="local-pill">LOCAL</span></div>
        <div className="project-meta"><div className="project-icon"><FolderGit2 size={22} /></div><strong>{project?.rootName ?? 'Hybrid Human AI 2D'}</strong><span>{t('projectRoot')}</span></div>
        <label className="field-label" htmlFor="document-path">{t('document')}</label>
        <div className="path-field"><input id="document-path" value={pathInput} onChange={(event) => setPathInput(event.target.value)} onKeyDown={(event) => { if (event.key === 'Enter') void loadDocument(pathInput); }} /><button onClick={() => void loadDocument(pathInput)} disabled={busy} title={t('open')}><ChevronRight size={16} /></button></div>
        <div className="file-tree-label">PROJECT MAPS</div>
        {[
          { path: 'assets/platformer/maps/level01.json', name: 'level01.json', folder: 'Lantern Run' },
          { path: 'editor/examples/village.json', name: 'village.json', folder: 'LLM example' },
          { path: 'editor/examples/layers.json', name: 'layers.json', folder: 'Five-layer schema' },
          { path: 'editor/examples/stage1.json', name: 'stage1.json', folder: 'JSON example' },
        ].map((file) => <button key={file.path} className={`file-row ${document?.path === file.path ? 'selected' : ''}`} onClick={() => void loadDocument(file.path)}><FileJson size={16} /><div><strong>{file.name}</strong><span>{file.folder}</span></div>{dirty && document?.path === file.path && <i />}</button>)}
        <div className="project-note"><Braces size={15} /><p>{t('sourceOfTruth')}</p></div>
      </aside>

      <main className="document-panel">
        <div className="document-toolbar"><div className="document-title"><FileJson size={18} /><div><strong>{document?.path.split('/').pop() ?? t('document')}</strong><span>{toolNames[activeTool][locale]} · {mapData ? t('mapWorkspace') : t('foundation')}</span></div></div><div className="document-actions"><span className={`dirty-state ${dirty ? 'is-dirty' : ''}`}>{dirty ? t('modified') : t('clean')}</span><button className="icon-button" onClick={() => void loadDocument(pathInput, true)} disabled={busy || !document} title={t('reload')}><RefreshCw size={16} /></button><button className="save-button" onClick={() => void save()} disabled={busy || !dirty || !document}><Save size={16} />{t('save')}</button></div></div>
        {(notice || error) && <div className={`notice ${error ? 'error' : ''}`}>{error ? <CircleAlert size={16} /> : <Check size={16} />}<span>{error || notice}</span></div>}
        <div className="editor-context"><span><span className="context-dot" />{mapData ? 'MAP' : 'JSON'}</span><span>{new Blob([content]).size} {t('bytes')}</span><span>{t('revision')}: {document?.revision.slice(0, 8) ?? '—'}</span>{mapData !== undefined && <div className="view-switch"><button className={viewMode === 'visual' ? 'active' : ''} onClick={() => setViewMode('visual')}><MapIcon size={13} />{t('visual')}</button><button className={viewMode === 'json' ? 'active' : ''} onClick={() => setViewMode('json')}><Code2 size={13} />JSON</button></div>}</div>
        {mapData && viewMode === 'visual' && document ? <MapEditor key={document.path} data={mapData} path={document.path} locale={locale} highlight={task?.path === document.path ? task.highlight : undefined} onChange={(next) => { setContent(JSON.stringify(next, null, 2)); setDirty(true); setNotice(''); setError(''); }} onNotice={setNotice} /> : <div className="code-wrap"><div className="line-numbers" aria-hidden="true">{content.split('\n').map((_, index) => <span key={index}>{index + 1}</span>)}</div><textarea aria-label="JSON document editor" spellCheck={false} value={content} onChange={(event) => { setContent(event.target.value); setDirty(true); setNotice(''); setError(''); }} /></div>}
        <div className="document-footer"><span>{mapData ? t('mapBody') : t('foundationBody')}</span><span>UTF-8 · LF</span></div>
      </main>

      <aside className="handoff-panel">
        <div className="panel-heading"><span>{t('task')}</span><Sparkles size={15} /></div>
        {task ? <section className="task-card"><div className="task-origin"><span><Sparkles size={13} />LLM</span><time>{new Date(task.createdAt).toLocaleTimeString(locale, { hour: '2-digit', minute: '2-digit' })}</time></div><h2>{task.title}</h2><p>{task.description}</p>{task.highlight && <div className="target-chip"><Activity size={13} />{t('highlight')}: {task.highlight}</div>}<div className="expected-action"><span>{t('expected')}</span><p>{task.expectedAction}</p></div>{document?.path !== task.path && <button className="request-button" onClick={() => openActivity(task)}>{t('openRequest')}<ChevronRight size={15} /></button>}</section> : <div className="empty-state"><Sparkles size={24} /><strong>{t('noTask')}</strong><p>{t('noTaskBody')}</p></div>}
        <div className="activity-heading"><span>{t('activity')}</span><span>{activities.length}</span></div>
        <div className="activity-list">{activities.length === 0 ? <p className="activity-empty">{t('noActivity')}</p> : activities.map((activity) => <button key={activity.id} className={`activity-row ${task?.id === activity.id ? 'active' : ''}`} onClick={() => openActivity(activity)}><span className="activity-icon"><Sparkles size={13} /></span><div><strong>{activity.title}</strong><span>{toolNames[activity.tool][locale]} · {activity.path.split('/').pop()}</span></div><ChevronRight size={13} /></button>)}</div>
        <div className="security-note"><span className="connection online"><i />{t('localSession')}</span><small>127.0.0.1 · protocol v1</small></div>
      </aside>
    </div>
  </div>;
}
