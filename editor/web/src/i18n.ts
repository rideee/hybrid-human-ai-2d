import type { EditorLocale, EditorToolId } from '@hha2d/shared';

const text = {
  en: {
    workspace: 'Workspace', project: 'Project', localSession: 'Local session', connected: 'Connected', reconnecting: 'Reconnecting',
    document: 'Document', open: 'Open', save: 'Save changes', reload: 'Reload', saved: 'Saved', modified: 'Modified', clean: 'Up to date',
    task: 'LLM handoff', noTask: 'No action requested', noTaskBody: 'When the model opens a tool, its changes and the expected next step will appear here.',
    expected: 'Your next step', activity: 'Session activity', noActivity: 'No LLM actions in this session yet.', foundation: 'Foundation workspace',
    foundationBody: 'Stage 1 provides secure JSON editing, revisions and LLM tool orchestration. Visual tools arrive in the following stages.',
    invalidJson: 'Invalid JSON. Fix the highlighted content before saving.', saveSuccess: 'Document saved atomically.', loadError: 'Unable to load document',
    projectRoot: 'Project root', openRequest: 'Open requested view', unsavedWarning: 'You have unsaved changes. Reload anyway?', conflict: 'The file changed externally. Your edits were preserved; review the conflict before overwriting.',
    tools: 'Tools', sourceOfTruth: 'Project JSON is the source of truth', bytes: 'bytes', revision: 'Revision', selection: 'Selection', highlight: 'Highlight',
    visual: 'Visual', mapWorkspace: 'Visual map workspace', mapBody: 'Culling renders visible tiles only. Brush strokes, rectangles and flood fills are single Undo/Redo commands.', stage: 'Stage 2 / 8',
  },
  pl: {
    workspace: 'Obszar roboczy', project: 'Projekt', localSession: 'Sesja lokalna', connected: 'Połączono', reconnecting: 'Łączenie ponowne',
    document: 'Dokument', open: 'Otwórz', save: 'Zapisz zmiany', reload: 'Wczytaj ponownie', saved: 'Zapisano', modified: 'Zmodyfikowano', clean: 'Aktualny',
    task: 'Przekazanie LLM', noTask: 'Brak oczekiwanej akcji', noTaskBody: 'Gdy model otworzy narzędzie, opis zmian i oczekiwany następny krok pojawią się tutaj.',
    expected: 'Twój następny krok', activity: 'Aktywność sesji', noActivity: 'W tej sesji nie ma jeszcze działań LLM.', foundation: 'Obszar fundamentu',
    foundationBody: 'Etap 1 zapewnia bezpieczny zapis JSON, revision i orkiestrację narzędzi przez LLM. Wizualne narzędzia powstaną w kolejnych etapach.',
    invalidJson: 'Nieprawidłowy JSON. Popraw zawartość przed zapisem.', saveSuccess: 'Dokument zapisany atomowo.', loadError: 'Nie można wczytać dokumentu',
    projectRoot: 'Katalog projektu', openRequest: 'Otwórz wskazany widok', unsavedWarning: 'Istnieją niezapisane zmiany. Wczytać plik ponownie?', conflict: 'Plik zmienił się zewnętrznie. Twoje zmiany zostały zachowane; przejrzyj konflikt przed nadpisaniem.',
    tools: 'Narzędzia', sourceOfTruth: 'JSON projektu jest źródłem prawdy', bytes: 'bajtów', revision: 'Revision', selection: 'Zaznaczenie', highlight: 'Podświetlenie',
    visual: 'Wizualnie', mapWorkspace: 'Wizualny obszar mapy', mapBody: 'Culling rysuje tylko widoczne kafle. Pociągnięcie, prostokąt i wypełnienie są pojedynczymi krokami Undo/Redo.', stage: 'Etap 2 / 8',
  },
} as const;

export type TranslationKey = keyof typeof text.en;
export const toolNames: Record<EditorToolId, Record<EditorLocale, string>> = {
  map: { en: 'Map editor', pl: 'Edytor mapy' }, scene: { en: 'Scene', pl: 'Scena' },
  inspector: { en: 'Inspector', pl: 'Inspector' }, assets: { en: 'Assets', pl: 'Zasoby' },
  gameplay: { en: 'Gameplay', pl: 'Gameplay' }, validation: { en: 'Validation & run', pl: 'Walidacja i uruchomienie' },
};
export function translator(locale: EditorLocale) { return (key: TranslationKey): string => text[locale][key]; }
