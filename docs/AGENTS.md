# Zasady pracy agentów LLM

**English:** [AGENTS.en.md](AGENTS.en.md)

## Priorytet kontraktów

Przed zmianą przeczytaj `CEL_PROJEKTU.md`, `docs/ARCHITECTURE.md`, `docs/LLM_ENGINE_MANUAL.pl.md`, istotne nagłówki z `include/engine/` oraz testy. Nie zgaduj istniejących API i nie zmieniaj publicznych kontraktów bez jawnego uzasadnienia oraz aktualizacji dokumentacji.

## Standard kodu

- Używaj C11 zgodnego z GCC, Clang i MSVC; nie używaj C++.
- Funkcje nazywaj `prefix_modulu_nazwa_akcji`.
- Główne typy struktur stosują PascalCase, stałe i enumeratory UPPER_SNAKE_CASE.
- Publiczne deklaracje znajdują się w `include/engine/`, implementacje w `src/`.
- Nie dodawaj ciał funkcji do nagłówków poza uzasadnionymi mikro-helperami matematycznymi.
- Przekazuj stan jawnie przez kontekst; nie wprowadzaj ukrytego stanu globalnego.
- Obsługuj błędy i nie zostawiaj pseudokodu ani pustych implementacji.

## Pamięć i symulacja

- Nie używaj bezpośrednio `malloc`, `calloc`, `realloc` ani `free` w systemach i pętli klatki.
- Od Etapu 1 korzystaj wyłącznie z jawnych aren i pul określonych przez API.
- Nie przechowuj wskaźników do Frame Arena poza cyklem jej ważności.
- Symulacja ma stały krok i stabilną kolejność systemów, zdarzeń oraz iteracji.
- Rdzeń `engine_core` nie może zależeć od Raylib, Nuklear, okna OS ani urządzeń wejścia.

## Dane i edytor

- Zapis JSON musi być deterministyczny, z alfabetycznie posortowanymi kluczami.
- Struktury serializowane lub edytowalne wymagają deskryptorów refleksji.
- Operacje edytora mają korzystać z Command Bus i obsługiwać Undo/Redo.
- Narzędzia specyficzne dla gry powstają jako `EditorTool`, nie jako rozszerzenia rdzenia.

## Sposób dostarczania zmian

1. Wykonuj małe, atomowe zadania bez niezwiązanych refaktoryzacji.
2. Dodaj lub zaktualizuj testy; dla błędu najpierw utwórz reprodukcję regresyjną.
3. Uruchom czysty build i `ctest --output-on-failure` z ostrzeżeniami jako błędami.
4. Zaktualizuj dokumentację w tym samym commicie.
5. Każdą zmianę dokumentacji dostarczaj jednocześnie po angielsku i po polsku. Wersja angielska jest domyślna na GitHub, a polska musi zachowywać równoważny zakres i aktualność. Nie tłumacz identyfikatorów API, ścieżek ani poleceń.
6. Aktualizuj `PROJECT_STATUS.md` i `PROJECT_STATUS.pl.md`: wykonane prace, kwestie nierozwiązane, blokady, dowody testów i skrót opublikowanego commita.
7. Każdy etap ogłaszaj jako „Etap X z 13 — nazwa”. Po zakończeniu poproś o wyraźną zgodę użytkownika przed rozpoczęciem kolejnego etapu.
8. Nie publikuj nieprzetestowanej zmiany jako zweryfikowanej; brak kompilatora lub inną blokadę zgłoś jawnie.

## Praca równoległa

Swarm jest dozwolony tylko dla rozłącznych modułów po ustaleniu wspólnych API. Agent nadrzędny odpowiada za kontrakty i integrację. Każdy wykonawca ma przypisane pliki, nie zmienia cudzych modułów i dostarcza własne testy.
