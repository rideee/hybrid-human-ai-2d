# Plan wdrożenia edytora webowego orkiestrowanego przez LLM

**English:** [WEB_EDITOR_PLAN.md](WEB_EDITOR_PLAN.md)

Status: **Etap 1 z 8 zaimplementowany i zweryfikowany lokalnie; Etap 2 oczekuje na zgodę użytkownika**
Projekt: Hybrid Human AI 2D  
Pierwszy kompletny odbiór: **Lantern Run**  
Model realizacji: **8 etapów**, każdy kończy się przede wszystkim lokalną weryfikacją, dokumentacją, commitem, publikacją i zgodą użytkownika przed kolejnym etapem. Pełne CI uruchamiamy przed releasem lub gdy wynika to z konkretnej potrzeby.

## 1. Cel i zasada nadrzędna

Zastąpić graficzny edytor Nuklear nowoczesnym, lokalnym edytorem webowym dla człowieka, zachowując silnik i narzędzia automatyzacji w C. Człowiek, LLM i runtime mają korzystać z tych samych wersjonowanych danych JSON, bez ręcznego przepisywania wygenerowanych plików.

Edytor ma być zestawem narzędzi, które LLM otwiera według potrzeb użytkownika. Przykład: po poleceniu „stwórz mapę wioski i pokaż ją w edytorze” model tworzy lub zmienia dane projektu, uruchamia edytor mapy z właściwym plikiem, zaznacza istotny obszar i jasno komunikuje, czego oczekuje od użytkownika.

**Źródłem prawdy są pliki projektu na dysku, a nie stan React, backend Node ani druga implementacja gry w JavaScript.**

## 2. Zatwierdzony zakres

- Lokalny backend Node.js i interfejs React + TypeScript dostępny przez `localhost`.
- Pełna edycja map, scen, encji, komponentów, prefabów, zasobów i relacji gameplayu.
- Automatyczne odświeżanie po zmianach LLM oraz ochrona niezapisanych zmian człowieka.
- Samodzielne otwieranie i przełączanie narzędzi przez LLM z wyraźnym opisem oczekiwanej akcji.
- Przełączany interfejs PL/EN; identyfikatory API i klucze JSON pozostają nieprzetłumaczone.
- Zachowanie istniejących formatów JSON i zgodności z Lantern Run.
- Uruchamianie walidatorów, testów, gry i pakowania z poziomu edytora.
- Usunięcie Nukleara dopiero po udowodnionej równoważności funkcji i akceptacji użytkownika.

### Poza pierwszym kamieniem milowym

- Publiczny hosting, konta użytkowników i współpraca sieciowa w czasie rzeczywistym.
- Przeniesienie silnika lub deterministycznej symulacji do JavaScript.
- Wbudowanie runtime Raylib w canvas przeglądarki.
- Edycja kodu C jako pełne IDE; edytor może odsyłać do plików i uruchamiać narzędzia, ale nie zastępuje środowiska programistycznego.
- Multiplayer, edycja na urządzeniach mobilnych i nieograniczony dostęp backendu do systemu plików.

## 3. Architektura docelowa

### 3.1 Moduły

- `editor/web/` — React, TypeScript, Vite, widoki narzędzi i lokalny stan roboczy.
- `editor/server/` — lokalny backend Node.js/TypeScript, API projektu, atomowy zapis, obserwowanie plików, zdarzenia i uruchamianie dozwolonych procesów.
- `editor/shared/` — kontrakty TypeScript, schematy JSON, polecenia otwierania narzędzi i typy zdarzeń wspólne dla frontend/backend.
- `src/editor/` i `engine_editor_core` — istniejąca logika C pozostaje podczas migracji; jej kontrakty są wykorzystywane lub przenoszone stopniowo bez zmiany deterministycznego rdzenia.
- `assets/`, `game/`, `include/`, `tools_cli/` — istniejące źródła danych, runtime i walidatory.

Układ katalogów można doprecyzować w Etapie 1 bez zmiany publicznych API silnika.

### 3.2 Frontend

- React odpowiada za panel projektu, listy, formularze, Inspector, dialogi i lokalizację.
- Mapa i scena używają Canvas 2D lub wyspecjalizowanego renderera webowego; DOM nie reprezentuje pojedynczych kafli.
- Widoki mają wspólny układ: pasek narzędzi, nawigacja projektu, obszar roboczy, Inspector i panel komunikatów.
- Edytor zachowuje zoom, przesunięcie, zaznaczenie i aktywne narzędzie niezależnie od danych na dysku.
- Każda operacja edycji jest komendą z Do/Undo/Redo; historia nie jest częścią zapisanego JSON, chyba że osobny kontrakt projektu stanowi inaczej.

### 3.3 Backend

Backend udostępnia wyłącznie operacje związane z wybranym katalogiem projektu:

- odczyt struktury projektu, map, metadanych i zasobów,
- walidowany, atomowy zapis JSON z zachowaniem deterministycznej kolejności kluczy,
- wersję/revision pliku opartą na hashu oraz wykrywanie konfliktów,
- zdarzenia o zmianach plików i otwartych narzędziach przez WebSocket/SSE,
- uruchamianie jawnie dozwolonych walidatorów, testów, buildów i gry,
- przekazanie żądania otwarcia narzędzia do aktywnej sesji przeglądarki.

Backend nie zawiera reguł gameplayu ani drugiej implementacji ECS. Gdy potrzebna jest autorytatywna walidacja lub transformacja danych, wywołuje narzędzie C.

### 3.4 Bezpieczeństwo lokalne

- Domyślne wiązanie wyłącznie z `127.0.0.1`/`::1`; brak otwartego serwera LAN bez osobnej zgody.
- Dostęp ograniczony do jawnie wybranego katalogu projektu.
- Normalizacja ścieżek, blokada path traversal, linków wychodzących poza projekt i zapisu plików wykonywalnych przez zwykłe API danych.
- Lista dozwolonych komend zamiast wykonywania dowolnego polecenia przesłanego przez przeglądarkę.
- Token sesji dla API i kanału zdarzeń oraz nagłówki ograniczające niepożądane żądania z innych stron.
- Limity rozmiaru danych, kontrolowane zamykanie procesów potomnych i czytelne logi bez sekretów.

## 4. Wspólny kontrakt danych

### 4.1 Zgodność

- Obecne pliki Lantern Run pozostają czytelne bez ręcznej konwersji.
- Każda nowa wersja schematu ma jawny numer i migrację oraz test poprawnych i niepoprawnych danych.
- Stabilne ID encji, prefabów, triggerów i zasobów nie mogą zmieniać się podczas zwykłego zapisu.
- Zapis jest deterministyczny, atomowy i nie pozostawia częściowo nadpisanego JSON.
- C pozostaje końcowym arbitrem poprawności danych wczytywanych przez grę; TypeScript dostarcza szybką walidację pomocniczą.

### 4.2 Metadane edytora

Osobne, wersjonowane metadane opisują:

- typy komponentów i pól z refleksji C,
- ograniczenia, wartości domyślne, enumeracje i wymagane zależności,
- typy encji i powiązania z zasobami,
- narzędzia edytora potrafiące obsłużyć dany typ,
- informacje potrzebne do wygenerowania Inspectorów bez duplikowania logiki w React.

Generator metadanych powinien korzystać z deskryptorów C tam, gdzie jest to możliwe. Ręczne duplikowanie listy pól jest dopuszczalne tylko jako udokumentowany wyjątek z testem synchronizacji.

### 4.3 Współpraca człowiek–LLM

Każdy otwarty dokument ma revision i stan „clean/dirty”.

- Zmiana zewnętrzna przy czystym dokumencie: automatyczne przeładowanie i zachowanie zaznaczenia, jeśli obiekt nadal istnieje.
- Zmiana zewnętrzna przy niezapisanych zmianach: brak cichego nadpisania; użytkownik widzi różnice i wybiera swoją wersję, wersję zewnętrzną albo świadomie zapisuje nową wersję.
- Zapis LLM przez API stosuje ten sam mechanizm revision co zapis człowieka.
- Operacje wskazują autora (`human`, `llm`, `migration`, `validator`) i czytelny opis w historii sesji.

## 5. Orkiestracja narzędzi przez LLM

LLM nie symuluje kliknięć. Korzysta z lokalnego, wersjonowanego żądania otwarcia narzędzia zawierającego co najmniej:

- identyfikator projektu,
- narzędzie (`map`, `scene`, `inspector`, `assets`, `gameplay`, `validation`),
- ścieżkę dokumentu,
- opcjonalne zaznaczenie encji/kafli/zasobu,
- obszar lub obiekt do podświetlenia,
- tytuł i opis wykonanej zmiany,
- jednoznaczną oczekiwaną akcję użytkownika,
- priorytet oraz informację, czy otwarcie może przerwać bieżącą edycję.

Przykład znaczenia: „Utworzyłem wioskę w `assets/maps/village.json`. Sprawdź oznaczone wejście i rozmieszczenie domów, a następnie zapisz mapę lub napisz, co mam zmienić”.

Zasady UX:

- Edytor wyraźnie pokazuje, że widok został otwarty przez LLM.
- Oczekiwana akcja jest widoczna w panelu zadania, a nie tylko w rozmowie.
- Niezapisana praca nie jest zamykana bez ostrzeżenia.
- Model może otworzyć właściwy widok, ale użytkownik zachowuje kontrolę nad zapisem konfliktów i uruchamianiem kosztownych operacji.
- Akcje modelu są odwracalne lub poprzedzone kopią/revision umożliwiającą powrót.

## 6. Moduły funkcjonalne

1. **Project Dashboard** — otwieranie projektu, stan zapisu, ostatnie dokumenty, walidacja i aktywność LLM.
2. **Map Editor** — warstwy, chunki, pędzle single/rectangle/flood/eraser/pipette/prefab, autotiling, właściwości kafli, siatka, pan/zoom i Undo/Redo.
3. **Scene / Entity Editor** — tworzenie, duplikowanie, usuwanie, zaznaczanie i rozmieszczanie encji oraz stabilne ID.
4. **Inspector** — wszystkie typy pól C, walidacja zakresów, komponenty i operacje Undo/Redo.
5. **Prefab Editor** — definicje, instancje, stosowanie zmian i zachowanie powiązań.
6. **Asset Browser** — tekstury, audio, tilesety, JSON, podgląd, referencje i manifesty.
7. **Gameplay Tools** — checkpointy, start/exit, przeciwnicy, flagi, przełączniki, bramy i relacje trigger_switch.
8. **Validation & Run** — wyniki walidacji C, testy, build, uruchomienie Lantern Run, logi i pakowanie.
9. **LLM Activity** — autor i zakres zmian, otwierane narzędzia, oczekiwana akcja oraz konflikty.

## 7. Etapy realizacji

### Etap 1 z 8 — Fundament, kontrakty i szkielet aplikacji

**Implementacja**

- Utworzyć frontend React/TypeScript/Vite, backend Node i wspólne typy.
- Dodać bezpieczne otwieranie projektu, odczyt/zapis przykładowego JSON, revision i atomowość.
- Zdefiniować kontrakt otwierania narzędzia przez LLM i pierwszą integrację z lokalną przeglądarką.
- Zbudować układ aplikacji, routing narzędzi, panel zadania użytkownika i podstawę PL/EN.
- Udokumentować zależności, komendy `npm run dev`, build produkcyjny i zasady bezpieczeństwa.

**Odbiór**

- Użytkownik otwiera projekt i zapisuje testowy JSON bez zmiany jego semantyki.
- LLM otwiera wskazany dokument w edytorze i wyświetla oczekiwaną akcję.
- Nie ma zapisu poza katalogiem projektu ani wykonywania dowolnych komend z API.
- Testy kontraktów backend/frontend przechodzą lokalnie.

### Etap 2 z 8 — Kompletny edytor map i pierwsza zgodność z Lantern Run

**Implementacja**

- Zaimplementować Canvas mapy, pan/zoom, siatkę, warstwy i wszystkie obecne pędzle.
- Dodać właściwości kafli, autotiling, prostokąt/flood/prefab oraz Command Bus frontendu.
- Otworzyć i zapisać `assets/platformer/maps/level01.json` bez utraty danych.
- Dodać walidację C, testy round-trip i podstawową obsługę dużych map.

**Odbiór**

- Użytkownik wykonuje pełny cykl edycji poziomu Lantern Run i uruchamia istniejącą grę na zapisanych danych.
- Undo/Redo przywraca dokładny dokument, a zapis jest deterministyczny.
- LLM tworzy mapę wioski i otwiera ją z zaznaczonym obszarem oraz instrukcją odbioru.
- Istniejące testy mapy i gry przechodzą.

### Etap 3 z 8 — Scena, encje, Inspector i prefaby

**Implementacja**

- Dodać hierarchię sceny, manipulację encjami, zaznaczanie i podgląd komponentów.
- Wygenerować metadane pól z refleksji C i zbudować uniwersalny Inspector.
- Obsłużyć dodawanie/usuwanie komponentów, usuwanie encji, duplikowanie i prefaby.
- Zachować dokładne przywracanie stanu przez Undo/Redo.

**Odbiór**

- Wszystkie typy pól obecnego Inspectora są edytowalne i walidowane.
- Encje oraz komponenty Lantern Run można zmienić bez ręcznej edycji JSON.
- Round-trip ECS/prefabów i testy granic przechodzą w C oraz web.
- LLM otwiera konkretną encję i podświetla pole wymagające decyzji użytkownika.

### Etap 4 z 8 — Zasoby i pełne narzędzia gameplayu

**Implementacja**

- Dodać Asset Browser, podgląd tekstur/audio, referencje i edycję manifestów.
- Zaimplementować edycję startu, wyjścia, checkpointów, przeciwników, flag i trigger_switch.
- Dodać graficzne łączenie źródła z bramą, walidację encji i stabilne ID relacji.
- Zapewnić zgodność z istniejącym formatem narzędzi C.

**Odbiór**

- Cały poziom Lantern Run, włącznie z celem i zasobami, można skonfigurować bez Nukleara.
- Uszkodzone referencje i nieprawidłowe relacje są wskazywane przed uruchomieniem.
- Testy deterministycznego zapisu, walidacji i Undo/Redo przechodzą.

### Etap 5 z 8 — Pełna synchronizacja i orkiestracja LLM

**Implementacja**

- Dodać obserwowanie plików, kanał zdarzeń, autorów zmian i automatyczne przeładowanie czystych dokumentów.
- Zaimplementować konflikty revision, podgląd różnic i ochronę niezapisanej pracy.
- Rozszerzyć otwieranie narzędzi o zaznaczenie, podświetlenie, priorytety i historię działań LLM.
- Dodać scenariusze wielu dokumentów i kolejkowanie żądań bez gubienia kontekstu.

**Odbiór**

- Zmiana LLM pojawia się automatycznie we właściwym widoku.
- Konflikt nigdy nie powoduje cichej utraty pracy człowieka.
- Użytkownik zawsze widzi, co model zmienił i jakiej akcji oczekuje.
- Testy integracyjne obejmują równoczesne zmiany, reconnect i zamknięcie/restart edytora.

### Etap 6 z 8 — Walidacja, uruchamianie i pipeline produkcyjny

**Implementacja**

- Dodać jednoklikowe uruchomienie walidatorów, testów, buildu i Lantern Run.
- Zintegrować manifest, pakowanie `.hha` i raportowanie wyników z narzędzi C.
- Dodać kontrolę procesów, logi, anulowanie i obsługę błędów kompilacji.
- Potwierdzić, że Release nie zależy od Node, React ani luźnych danych edytora.

**Odbiór**

- Użytkownik przechodzi od edycji do uruchomienia gry jednym przyciskiem.
- Błąd walidacji prowadzi do konkretnego pliku/obiektu w edytorze.
- Produkcja Release i wszystkie istniejące testy C przechodzą bez edytora webowego.
- LLM może otworzyć panel błędu i wskazać wymaganą poprawkę.

### Etap 7 z 8 — UX, PL/EN, dostępność i odporność

**Implementacja**

- Dopracować ciemny/jasny lub spójny profesjonalny motyw, skróty, menu, focus i responsywność desktopową.
- Ukończyć tłumaczenia PL/EN oraz testy przełączania bez utraty stanu.
- Dodać obsługę klawiatury, czytelne kontrasty, etykiety i podstawową dostępność.
- Przeprowadzić testy wydajności map/scen, limitów, nieprawidłowych danych i długich sesji.

**Odbiór**

- Główne operacje są dostępne z klawiatury i mają spójne skróty.
- Interfejs PL/EN jest kompletny; identyfikatory techniczne pozostają stabilne.
- Nie ma martwych kontrolek, utraty zaznaczenia ani niekontrolowanego wzrostu pamięci w scenariuszach odbioru.
- Wyniki wydajności są zapisane jako pomiary środowiska, nie uniwersalne obietnice.

### Etap 8 z 8 — Równoważność, usunięcie Nukleara i wydanie

**Implementacja**

- Wykonać macierz porównawczą wszystkich funkcji Nuklear/`engine_editor` z nowym edytorem.
- Przeprowadzić kompletny scenariusz Lantern Run: LLM tworzy mapę wioski, otwiera narzędzia, człowiek edytuje, zapisuje, uruchamia i odbiera grę.
- Usunąć cele, źródła i zależności Nuklear dopiero po akceptacji równoważności; zachować potrzebną logikę `engine_editor_core` i testy headless.
- Zaktualizować architekturę, podręczniki, przewodniki LLM, README i pamięć projektu.
- Wykonać czysty build oraz przygotować wersjonowane wydanie.

**Odbiór**

- Nie ma regresji funkcji wymaganych do pełnej edycji Lantern Run.
- Projekt buduje się bez Nukleara, a Release gry pozostaje niezależny od wszystkich narzędzi edytora.
- Testy C, backendu, frontendu i E2E przechodzą lokalnie oraz w CI.
- Użytkownik akceptuje graficzny workflow przed oznaczeniem kamienia milowego jako ukończonego.

## 8. Strategia testów

- **C:** obecne testy headless, round-trip, deterministyczny JSON, ECS, mapy, trigger_switch, produkcja i Lantern Run.
- **Backend:** ścieżki, bezpieczeństwo, atomowy zapis, revision, konflikty, obserwowanie plików i kontrola procesów.
- **Frontend:** komendy, Undo/Redo, formularze, lokalizacja, routing narzędzi i stan dokumentu.
- **Integracja:** LLM/tool request → otwarty widok → zmiana JSON → walidator C → gra.
- **E2E:** automatyzacja przeglądarki dla głównych scenariuszy oraz osobne ręczne testy graficzne.
- **CI przed releasem:** MSVC, GCC i Clang dla C; wspierana wersja Node dla backend/frontend; build produkcyjny aplikacji. Nie uruchamiamy pełnego CI rutynowo po każdym etapie.
- Każda naprawiona awaria lub utrata danych wymaga najpierw reprodukcji regresyjnej.

## 9. Wydajność i niezawodność

- Renderować tylko widoczny obszar mapy/sceny; nie tworzyć elementów DOM dla wszystkich kafli.
- Unikać kopiowania całego dokumentu przy każdym ruchu myszy; aktualizacje i historia mają kontrolowany rozmiar.
- Zapisy są debounce’owane tylko dla operacji jawnie automatycznych; zwykły Save pozostaje przewidywalny.
- Backend ogranicza równoległe buildy i poprawnie zamyka procesy przy wyjściu.
- Kryteria wydajności doprecyzować po pomiarach Etapu 2 na reprezentatywnej mapie i komputerze deweloperskim.

## 10. Dokumentacja i dostarczanie

Każdy etap aktualizuje równocześnie dokumentację EN/PL, pamięć projektu, instrukcje uruchomienia, kontrakty i testy. Commity są atomowe i publikowane na `main` po lokalnej weryfikacji. Pełny wynik GitHub Actions jest wymagany przed releasem; wcześniej CI uruchamiamy tylko przy konkretnej potrzebie.

Podczas realizacji ogłaszamy **„Etap X z 8 — nazwa”** i pytamy o zgodę przed rozpoczęciem następnego. Swarm jest opcjonalny wyłącznie dla rozłącznych modułów po ustaleniu wspólnych kontraktów; integracja pozostaje odpowiedzialnością agenta nadrzędnego.

## 11. Orientacyjny nakład

| Zakres | Szacunek |
|---|---:|
| Etap 1 — fundament | 2–4 dni robocze |
| Etap 2 — mapy | 4–7 dni |
| Etap 3 — scena/Inspector/prefaby | 4–6 dni |
| Etap 4 — zasoby/gameplay | 3–5 dni |
| Etap 5 — synchronizacja/LLM | 3–5 dni |
| Etap 6 — pipeline | 2–4 dni |
| Etap 7 — UX i odporność | 3–5 dni |
| Etap 8 — migracja i wydanie | 2–3 dni |

Pełny zakres szacunkowo **23–39 dni roboczych**, zależnie od jakości graficznej, zakresu prefabów i liczby poprawek integracyjnych. Pierwszy użyteczny workflow mapy powstaje po Etapie 2; szacunek nie zastępuje przeglądu zakresu po każdym etapie.

## 12. Końcowa definicja ukończenia

Kamień milowy jest ukończony, gdy LLM może utworzyć kompletny poziom Lantern Run, otworzyć właściwe narzędzie z jasno opisaną akcją dla człowieka, a użytkownik może bezpiecznie zmodyfikować wszystkie dane poziomu w edytorze PL/EN, zapisać je, uruchomić walidację i zagrać bez ręcznej edycji JSON. Zmiany zewnętrzne nie powodują utraty pracy, wszystkie testy przechodzą, Nuklear nie jest już wymagany, a Release gry pozostaje samodzielny.
