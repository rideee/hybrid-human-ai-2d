# Tworzenie narzędzi edytora

**English:** [TOOL_CREATION_GUIDE.md](TOOL_CREATION_GUIDE.md)

## Zasada

Narzędzie dodaje workflow i dane gry bez zmiany `engine_core`. Logikę niezależną od GUI umieść w `src/editor/tools/`, publiczny kontrakt w `include/engine/`, a opcjonalny panel Nuklear w aplikacji edytora. Narzędzie otrzymuje wszystkie zależności przez `EditorToolContext`; nie używa globalnego stanu.

## Deskryptor i cykl życia

```c
static EngineStatus ENGINE_CALL tool_init(EditorToolContext *ctx, void *user_data)
{
    MyTool *tool = (MyTool *)user_data;
    if (ctx == NULL || tool == NULL || ctx->editor == NULL) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    tool->last_entity = ECS_INVALID_ENTITY;
    return ENGINE_STATUS_OK;
}

static void ENGINE_CALL tool_gui(EditorToolContext *ctx, void *user_data)
{
    MyTool *tool = (MyTool *)user_data;
    if (ctx->editor->selection.type == EDITOR_SELECTION_ENTITY) {
        tool->last_entity = ctx->editor->selection.entity;
    }
}

static void ENGINE_CALL tool_shutdown(EditorToolContext *ctx, void *user_data)
{
    MyTool *tool = (MyTool *)user_data;
    (void)ctx;
    tool->last_entity = ECS_INVALID_ENTITY;
}
```

Zainicjuj rejestr areną i kontekstem, następnie przekaż kompletny `EditorTool` do `editor_tool_register`. `on_shutdown` jest wywoływane tylko dla pomyślnie zarejestrowanych narzędzi. Zamknij rejestr przed unieważnieniem areny. Rejestracja, zamknięcie i ponowna inicjalizacja nie mogą pozostawiać aktywnych callbacków ani zasobów.

## Dane, refleksja i GUI

- Edytowalne struktury otrzymują `FieldDescriptor` i `StructDescriptor`.
- Korzystaj z `ctx->reflection`, aby współdzielić typy z dynamicznym Inspectorem.
- Nie umieszczaj typów Nuklear w publicznym API narzędzia.
- `ctx->gizmos` rysuje pomocnicze linie i prostokąty przez callbacki, nie przez Raylib w rdzeniu.
- `ctx->tilemap` umożliwia odczyt mapy; edycje świata wykonuj przez Command Bus.

## Undo/Redo i zapis

Każda mutacja danych projektu powinna być jedną komendą z trwałym payloadem w `ctx->editor->commands.arena`. Zachowaj poprzedni i następny stan, odrzucaj edycję poza EDIT i nie używaj pamięci klatkowej w historii. Operacja wsadowa, np. połączenie wielu fal wrogów, powinna być jednym wpisem historii.

Zapis JSON musi być deterministyczny: alfabetyczne klucze obiektów, stabilna kolejność tablic, jawny `schema_version`, pełna walidacja i atomowa podmiana pliku. Round-trip nie może wymagać ręcznych poprawek ani restartu. Stabilne ID relacji są lepsze niż indeksy tablicy, które mogą się zmienić po usunięciu.

## PLAY i testy

Oddziel definicję narzędzia od jego wykonania. Dane edytora powinny być możliwe do zapisu w EDIT, a wykonanie powinno korzystać z istniejących zdarzeń, flag i systemów. Test headless powinien sprawdzić:

1. udaną i błędną rejestrację, duplikaty, pojemność, kolejność shutdown i reinit;
2. Do/Undo/Redo, w tym kolejność danych po usunięciu;
3. deterministyczny JSON, błędne dane i walidację encji;
4. wykonanie relacji w PLAY i po ponownym wczytaniu;
5. brak zależności Release od narzędzia.

Uruchom `engine_editor_tool_headless` i pełne CTest na MSVC, GCC oraz Clang. Kompilacja `engine_editor` sprawdza integrację panelu, a osobny build `engine_game` potwierdza wyłączenie narzędzi z Release.

## Kolejne narzędzia

- **Dialogi:** węzły i przejścia o stabilnych ID, walidacja niedozwolonych krawędzi, podgląd wyborów w PLAY.
- **Fale wrogów:** punkty spawnu, grupy encji, opóźnienia i jedna komenda dla całej konfiguracji fali.
- **Krzywe patrolu:** punkty kontrolne, gizmos, walidacja osiągalności i podgląd trasy bez mutowania symulacji w EDIT.

Wzorcem jest `src/editor/tools/tool_trigger_switch.c`: nie zmienia ECS ani pętli silnika, tylko dostarcza dane relacji, walidację, zapis i wykonanie na istniejących `EventQueue`/`WorldFlags`.
