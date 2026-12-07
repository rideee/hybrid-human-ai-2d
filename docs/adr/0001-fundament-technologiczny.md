# ADR 0001: Fundament technologiczny

**English:** [0001-technology-foundation.md](0001-technology-foundation.md)

- Status: zaakceptowana
- Data: 2026-12-07

## Kontekst

Silnik ma być rozwijany przez człowieka i niezależne sesje LLM. Najważniejsze są przewidywalność, czytelne kontrakty, automatyczna walidacja oraz brak zależności rdzenia od GUI.

## Decyzja

1. Implementacja korzysta z C11 i zachowuje zgodność z C11/C17.
2. CMake 3.20 jest jedynym systemem konfiguracji builda.
3. `engine_core` jest biblioteką statyczną bez zależności platformowych.
4. `engine_headless` jest obowiązkowym kanałem testów i diagnostyki.
5. Raylib 5.5, Nuklear i cJSON są jedynymi planowanymi zależnościami zewnętrznymi.
6. Raylib i Nuklear należą do warstw graficznych; nie mogą być wymagane przez rdzeń.
7. Publiczne API jest wersjonowane niezależnie od wersji semantycznej przez generację ABI.
8. Ostrzeżenia kompilatora są traktowane jako błędy we wszystkich własnych celach.
9. Każdy etap musi kończyć się kompilacją, testami i aktualną dokumentacją.

## Konsekwencje

Integracje platformowe wymagają osobnych modułów i adapterów. Dodanie zależności lub zmiana kontraktu publicznego wymaga przeglądu architektury. Brak zainstalowanego kompilatora blokuje odbiór etapu, nawet jeśli konfiguracja i kod zostały utworzone.
