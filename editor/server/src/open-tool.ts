const baseUrl = process.env.EDITOR_URL || 'http://127.0.0.1:7100';
const documentPath = process.argv[2] || 'editor/examples/stage1.json';
const expectedAction = process.argv.slice(3).join(' ') || 'Review the document and save it or tell the model what to change.';
const session = await fetch(`${baseUrl}/api/session`).then((response) => response.json()) as { token: string };
const response = await fetch(`${baseUrl}/api/tools/open`, {
  method: 'POST',
  headers: { Authorization: `Bearer ${session.token}`, 'Content-Type': 'application/json' },
  body: JSON.stringify({
    projectId: 'local', tool: 'map', path: documentPath,
    selection: 'places', highlight: 'workshop',
    title: 'Village draft created by LLM',
    description: `The model prepared ${documentPath} and opened its map tool.`,
    expectedAction, priority: 'normal', interrupt: false,
  }),
});
if (!response.ok) throw new Error(`Unable to open tool: ${response.status} ${await response.text()}`);
console.log(await response.json());
