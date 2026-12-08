# Lokalny edytor webowy

**English:** [WEB_EDITOR.md](WEB_EDITOR.md)

Edytor webowy jest nowym obszarem roboczym dla człowieka w Hybrid Human AI 2D. Silnik C pozostaje autorytatywny dla symulacji i walidacji, a źródłem prawdy są pliki JSON projektu na dysku.

Kompletny plan migracji znajduje się w [WEB_EDITOR_PLAN.pl.md](WEB_EDITOR_PLAN.pl.md).

## Stan Etapu 2

Etapy 1–2 z 8 zapewniają bezpieczny szkielet aplikacji i wizualny workflow map. Etap 2 obsługuje bez konwersji zarówno kompaktowy format Lantern Run, jak i pięciowarstwowy schemat 1 edytora C.

Zaimplementowano:

- responsywny workstation React + TypeScript + Vite z nawigacją PL/EN;
- lokalne API Node.js odczytujące i atomowo zapisujące JSON projektu;
- deterministyczną kolejność kluczy, revision SHA-256 i odrzucanie nieaktualnych zapisów;
- rendering Canvas 2D z cullingiem widocznych kafli, pan, zoom wokół kursora, siatką, chunkami, znacznikami start/exit i podświetleniem LLM;
- pięć edytowalnych warstw z kontrolą widoczności dla map schematu 1;
- pędzle: ołówek/pociągnięcie, prostokąt, flood-fill, gumka, pipeta i jednokaflowy prefab pięciu warstw;
- właściwości ID/maska kafla, podgląd autotilingu 4/8 sąsiadów i paletę map kompaktowych;
- frontendowy Command Bus z dokładnym Undo/Redo dokumentu, obcinaniem gałęzi redo, limitem 50 komend i skrótami klawiatury;
- stan clean/dirty, zapis i ponowne wczytanie oraz pomocniczy widok JSON;
- wersjonowane żądania LLM otwierające narzędzie z zaznaczeniem, podświetleniem, opisem i jasną oczekiwaną akcją użytkownika;
- bieżącą aktywność narzędzi przez Server-Sent Events;
- nasłuchiwanie wyłącznie loopback, kontrolę lokalnego origin, token sesji, ograniczenie do katalogu projektu, dostęp tylko do JSON i limit żądania 1 MiB.

Przykłady obejmują prawdziwy `assets/platformer/maps/level01.json`, utworzoną przez LLM `editor/examples/village.json` oraz `editor/examples/layers.json` z kompletnym schematem pięciu warstw.

Jeszcze nie zaimplementowano: Inspectora scen/encji, generowanych metadanych refleksji C, podglądu zasobów, graficznych relacji gameplayu, interfejsu rozwiązywania konfliktów, obserwowania plików ani uruchamiania procesów z listy dozwolonych. Pełna edycja obiektów gry należy do Etapów 3–4, synchronizacja i kontrolki uruchamiania do Etapów 5–6.

## Wymagania

- Node.js **20.19 lub nowszy** (zalecany Node 22 LTS);
- npm dołączony do Node.js;
- aktualna przeglądarka desktopowa.

Toolchain C nie jest wymagany dla samego szkieletu Etapu 1. Pozostaje wymagany dla silnika, Lantern Run i walidacji C.

## Uruchomienie lokalne

Z katalogu głównego repozytorium:

```sh
cd editor
npm install
npm run dev
```

Otwórz `http://127.0.0.1:7100/`. Vite wiąże się wyłącznie z interfejsem loopback. Domyślnym dokumentem jest grywalny `assets/platformer/maps/level01.json`.

Używaj paska pędzli lub skrótów B/R/F/E/I/P. Przeciąganie prawym przyciskiem myszy lub z Shift przesuwa widok, a kółko zmienia zoom. Ctrl+Z cofa, Ctrl+Shift+Z lub Ctrl+Y ponawia. G przełącza siatkę. Pociągnięcie, prostokąt, wypełnienie i zastosowanie prefabu tworzą pojedynczą komendę historii.

Po edycji poprawnego JSON wybierz **Zapisz zmiany**. Konflikt powoduje błąd zamiast cichego nadpisania innej revision. **Wczytaj ponownie** odczytuje plik od nowa; nie używaj tego do porzucania niezapisanej pracy, chyba że właśnie to zamierzasz.

## Przykład przekazania narzędzia przez LLM

Pozostaw serwer edytora uruchomiony, a następnie wykonaj z katalogu `editor/`:

```sh
npm run open-tool -- editor/examples/village.json "Sprawdź podświetlony warsztat, wypróbuj Undo/Redo i zatwierdź układ wioski."
```

CLI wysyła wersjonowane żądanie do `/api/tools/open`. Interfejs wybiera edytor mapy i dokument, centruje oraz podświetla kafel `26,6` i przedstawia oczekiwaną akcję. To bezpośrednia orkiestracja narzędzia, a nie symulowanie kliknięć.

Ustaw `EDITOR_URL` tylko wtedy, gdy lokalny edytor używa innego lokalnego adresu lub portu.

## Build i test produkcyjnego uruchomienia

```sh
cd editor
npm test
npm run lint --workspace web
npm run build
npm start
```

Następnie otwórz `http://127.0.0.1:7100/`. Po zakończeniu zatrzymaj serwer przez `Ctrl+C`.

`npm start` serwuje `web/dist` i API z tego samego lokalnego procesu Node. Opcjonalne zmienne środowiskowe:

| Zmienna | Przeznaczenie | Wartość domyślna |
|---|---|---|
| `PORT` | Lokalny port HTTP | `7100` |
| `EDITOR_PROJECT_ROOT` | Jawny katalog główny projektu | Katalog główny repozytorium |
| `EDITOR_WEB_ROOT` | Katalog zbudowanego frontendu | `editor/web/dist` |
| `EDITOR_SESSION_TOKEN` | Zewnętrznie dostarczony token sesji | Losowy dla każdego procesu |

Nie wystawiaj tego serwera deweloperskiego do sieci LAN ani publicznego internetu.

## Kontrakt API

Wersja protokołu: **1**. Poza `GET /api/session` żądania API wymagają `Authorization: Bearer <token>`. Endpoint SSE akceptuje również token w parametrze zapytania, ponieważ przeglądarkowe `EventSource` nie pozwala ustawić nagłówka autoryzacji.

| Endpoint | Przeznaczenie |
|---|---|
| `GET /api/session` | Ustanowienie lokalnej sesji przeglądarki i odczyt wersji protokołu |
| `GET /api/project` | Odczyt metadanych prezentacji lokalnego projektu |
| `GET /api/document?path=<względny-json>` | Odczyt danych i bieżącej revision |
| `PUT /api/document` | Atomowy zapis `{ path, data, baseRevision, author }` |
| `POST /api/tools/open` | Otwarcie narzędzia przez `OpenToolRequest` |
| `GET /api/activities` | Odczyt listy aktywności w pamięci sesji |
| `GET /api/events?token=<token>` | Zdarzenia `tool-open` i `document-saved` |

Ścieżki muszą być względnymi ścieżkami `.json` wewnątrz projektu. Ścieżki bezwzględne, traversal, ucieczki przez symlinki, błędny JSON i nieaktualne revision są odrzucane. Bieżąca lista aktywności należy do sesji i znika po restarcie serwera.

## Granica bezpieczeństwa

Backend jest przeznaczony dla jednego zaufanego użytkownika lokalnego i zaufanego lokalnego procesu LLM. Nie zapewnia kont, współpracy zdalnej, wykonywania dowolnych komend ani nieograniczonego dostępu do systemu plików. Otwieraj wyłącznie zaufane projekty: otwarcie projektu daje lokalnej usłudze dostęp do JSON w jego drzewie katalogów.

## Dowody weryfikacji

Etapy 1–2 zweryfikowano lokalnie 2026-12-08:

- 15/15 testów serwera/modelu edytora zaliczonych, w tym dokładne Undo/Redo, prefab, autotiling, deterministyczne pędzle, błędne schematy i mapa 512 × 512;
- produkcyjny build TypeScript i Vite zaliczony;
- ESLint zaliczony;
- w rzeczywistej przeglądarce sprawdzono ołówek, prostokąt, zapis, Undo/Redo, nawigację, PL/EN i przekazanie wioski przez LLM;
- edytowany i zapisany poziom Lantern Run przeszedł wszystkie siedem skoncentrowanych testów C: gameplay, tilemap/fizykę, editor/map/tool, pakowanie i walidację paczki;
- oryginalny poziom Lantern Run został przywrócony po teście zgodności;
- kontrola renderowania 1600 × 960 potwierdziła canvas, pasek narzędzi, Inspector, warstwy i podświetlenie LLM;
- `npm audit` wcześniej zgłosił 0 podatności; Etap 2 nie dodał żadnej nowej zależności.

Pełne CI na wielu kompilatorach rezerwujemy dla konkretnej potrzeby lub bramki release, zgodnie z zatwierdzoną polityką testów.
