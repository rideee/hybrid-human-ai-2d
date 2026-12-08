export const EDITOR_PROTOCOL_VERSION = 1;
export const MAX_JSON_BYTES = 1024 * 1024;

export type EditorLocale = 'pl' | 'en';
export type EditorToolId = 'map' | 'scene' | 'inspector' | 'assets' | 'gameplay' | 'validation';
export type ChangeAuthor = 'human' | 'llm' | 'migration' | 'validator';

export interface ProjectInfo {
  name: string;
  rootName: string;
  defaultDocument: string;
  protocolVersion: number;
}

export interface EditorDocument {
  path: string;
  data: unknown;
  revision: string;
}

export interface SaveDocumentRequest {
  path: string;
  data: unknown;
  baseRevision: string;
  author: ChangeAuthor;
}

export interface SaveDocumentResponse extends EditorDocument {
  savedAt: string;
}

export interface OpenToolRequest {
  projectId: string;
  tool: EditorToolId;
  path: string;
  selection?: string;
  highlight?: string;
  title: string;
  description: string;
  expectedAction: string;
  priority: 'low' | 'normal' | 'high';
  interrupt: boolean;
}

export interface ToolActivity extends OpenToolRequest {
  id: string;
  author: 'llm';
  createdAt: string;
}

export interface ApiErrorBody {
  error: string;
  code: string;
  current?: EditorDocument;
}

export function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === 'object' && value !== null && !Array.isArray(value);
}

export function isOpenToolRequest(value: unknown): value is OpenToolRequest {
  if (!isRecord(value)) return false;
  const tools: EditorToolId[] = ['map', 'scene', 'inspector', 'assets', 'gameplay', 'validation'];
  const priorities = ['low', 'normal', 'high'];
  return typeof value.projectId === 'string' && value.projectId.length > 0 && value.projectId.length <= 128
    && tools.includes(value.tool as EditorToolId)
    && typeof value.path === 'string' && value.path.length > 0
    && typeof value.title === 'string' && value.title.length > 0 && value.title.length <= 200
    && typeof value.description === 'string' && value.description.length > 0 && value.description.length <= 2000
    && typeof value.expectedAction === 'string' && value.expectedAction.length > 0 && value.expectedAction.length <= 1000
    && priorities.includes(value.priority as string)
    && typeof value.interrupt === 'boolean'
    && (value.selection === undefined || typeof value.selection === 'string')
    && (value.highlight === undefined || typeof value.highlight === 'string');
}
