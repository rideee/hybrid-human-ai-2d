import type { EditorDocument, ProjectInfo, SaveDocumentResponse, ToolActivity } from '@hha2d/shared';

let tokenPromise: Promise<string> | undefined;
async function token(): Promise<string> {
  tokenPromise ??= fetch('/api/session').then(async (response) => {
    if (!response.ok) throw new Error('Local editor session unavailable.');
    return ((await response.json()) as { token: string }).token;
  });
  return tokenPromise;
}

async function request<T>(path: string, init: RequestInit = {}): Promise<T> {
  const response = await fetch(path, { ...init, headers: { ...init.headers, Authorization: `Bearer ${await token()}`, 'Content-Type': 'application/json' } });
  const body = await response.json();
  if (!response.ok) {
    const error = new Error(body.error || 'Editor request failed.') as Error & { code?: string; current?: EditorDocument };
    error.code = body.code;
    error.current = body.current;
    throw error;
  }
  return body as T;
}

export const editorApi = {
  project: () => request<ProjectInfo>('/api/project'),
  document: (path: string) => request<EditorDocument>(`/api/document?path=${encodeURIComponent(path)}`),
  save: (path: string, data: unknown, baseRevision: string) => request<SaveDocumentResponse>('/api/document', {
    method: 'PUT', body: JSON.stringify({ path, data, baseRevision, author: 'human' }),
  }),
  activities: () => request<ToolActivity[]>('/api/activities'),
  events: async (onTool: (activity: ToolActivity) => void, onConnection: (connected: boolean) => void): Promise<() => void> => {
    const source = new EventSource(`/api/events?token=${encodeURIComponent(await token())}`);
    source.addEventListener('tool-open', (event) => onTool(JSON.parse((event as MessageEvent).data)));
    source.onopen = () => onConnection(true);
    source.onerror = () => onConnection(false);
    return () => source.close();
  },
};
