# Plan grywalnego demo platformowego 2D

**English:** [PLAYABLE_DEMO_PLAN.md](PLAYABLE_DEMO_PLAN.md)

Status: **Etapy 1–6 zaimplementowane i zweryfikowane technicznie; oczekiwany lokalny odbiór rozgrywki przez użytkownika**
Projekt nadrzędny: Hybrid Human AI 2D `v0.12.0`  
Model realizacji: **6 etapów**, z których każdy zostanie zaimplementowany, przetestowany, udokumentowany, zcommitowany, wysłany i zaakceptowany przed rozpoczęciem następnego.

## 1. Cel

Stworzyć małą, ale rzeczywiście grywalną platformówkę pokazującą silnik podczas zwykłej interakcji gracza, a nie wyłącznie przez nagrany scenariusz headless.

Gracz ma uruchomić grę, poruszać się i skakać po ręcznie zaprojektowanym poziomie, unikać prostego przeciwnika lub go pokonać, aktywować przełącznik otwierający bramę, dotrzeć do wyjścia oraz po ponownym uruchomieniu przywrócić postęp z checkpointu.

Demo ma korzystać z istniejącego silnika bez przenoszenia logiki konkretnej gry do `engine_core`. Obecny automatyczny vertical slice `game/demo.c` pozostaje nietknięty jako test regresyjny.

## 2. Zakres

### Zawarte

- Jeden dopracowany poziom zapewniający około 5–10 minut pierwszej rozgrywki.
- Graficzna aplikacja Raylib z klawiaturą i symulacją o stałym kroku.
- Ruch gracza: bieg, skok, grawitacja, coyote time, buforowanie skoku, kolizje, platformy one-way oraz slope tam, gdzie poprawia poziom.
- Stany animacji gracza: idle, run, jump/fall, hurt lub defeat.
- Jeden deterministyczny typ przeciwnika z patrolem, reakcją na krawędź/ścianę, kontaktem z graczem i prostym pokonywaniem przez skok na niego.
- Pułapki, pokonanie gracza, respawn i checkpoint.
- Cel oparty na przełączniku/bramie oraz wyjście kończące poziom.
- Kamera podążająca za graczem z limitami i dobrą widocznością pobliskich zagrożeń.
- Tymczasowe, a następnie docelowe sprite’y, tileset, efekty dźwiękowe i opcjonalna krótka muzyka.
- Minimalny HUD oraz komunikaty startu/ukończenia/porażki; bez złożonego systemu menu.
- Save/Load checkpointu i istotnego postępu z wersją schematu i obsługą uszkodzeń.
- Deterministyczne testy gameplay headless oraz build produkcyjny korzystający wyłącznie z wersjonowanego archiwum zasobów.
- Dokumentacja użytkownika i dewelopera po angielsku i polsku.

### Wyłączone bez osobnej zgody

- Wiele poziomów, bossowie, ekwipunek, dialogi, generowanie proceduralne i złożony system walki.
- Sieć, multiplayer, urządzenia mobilne, gamepad i lokalizacja tekstów gry poza dokumentacją angielską/polską.
- Nowe biblioteki zewnętrzne.
- Funkcje silnika ogólnego przeznaczenia niezwiązane z demo.
- Nowe narzędzia edytora bez wykazanej powtarzalnej potrzeby; najpierw używane są istniejące pędzle, Inspector, triggery i tryb PLAY.

## 3. Architektura i dane

- Kod gry znajdzie się w osobnym katalogu `game/platformer/`, oddzielonym od referencyjnego demo.
- Graficzny plik wykonywalny i headlessowe testy gameplayu będą współdzielić ten sam kod symulacji.
- Wywołania platformy/urządzeń pozostaną poza deterministycznymi systemami gry.
- Encje, komponenty, zdarzenia, flagi świata, animacje, fizyka, zasoby i zapisy będą korzystać z publicznych API silnika.
- Stan należący do gry będzie mieć jawną własność aren i stałe pojemności. Żaden wskaźnik do Frame Arena nie przetrwa jej czasu życia.
- Mapa, sprite’y, audio i konfiguracja będą wczytywane przez pipeline zasobów. Release nie odczyta luźnych plików edytora.
- Symulacja będzie mieć stabilną kolejność aktualizacji i odtwarzalne wejście logiczne. Rendering i mierzony czas nie wpłyną na wynik gameplayu.
- Każda niezbędna zmiana publicznego API silnika będzie osobno uzasadnionym zadaniem kompatybilności z dokumentacją API i testami na wszystkich kompilatorach.

## 4. Etapy realizacji

### Etap 1 z 6 — Runtime grywalny i kontrakty gameplayu

**Implementacja**

- Zdefiniować kontrakty gracza, przeciwnika, checkpointu, przełącznika/bramy, wyjścia i zapisu dynamicznego.
- Dodać wspólną inicjalizację/shutdown symulacji platformówki i punkty wejścia stałego ticku.
- Dodać start graficznej aplikacji Raylib, logiczne wejście klawiatury, obsługę resize i czyste zamknięcie.
- Dodać punkty wejścia headless korzystające z tej samej symulacji.

**Odbiór**

- Okno poprawnie otwiera się i zamyka.
- Logiczne wejście klawiatury dociera do kodu stałego ticku bez zależności symulacji od urządzeń.
- Deterministyczny replay daje ten sam stan początkowego scenariusza w testach headless.
- Istniejące testy silnika i pierwotny vertical slice nadal przechodzą.

### Etap 2 z 6 — Kontroler gracza i interaktywny poziom

**Implementacja**

- Zaimplementować bieg, skok, grawitację, coyote time, buforowanie wejścia, reakcję kolizji, pułapki, porażkę i respawn.
- Utworzyć pierwszy kompletny układ poziomu przy użyciu istniejących możliwości mapy/edycji.
- Dodać przejścia animacji gracza oraz podążanie/limity kamery.

**Odbiór**

- Poziom można przejść od startu do tymczasowego wyjścia przy użyciu prawdziwej klawiatury.
- Gracz nie przenika przez pełne kafle w testowanym zakresie ruchu.
- Buforowanie skoku, coyote time, platformy one-way, respawn i granice kamery mają testy automatyczne.
- Wynik gameplayu nie zależy od liczby klatek renderingu.

### Etap 3 z 6 — Przeciwnik, cel, checkpoint i Save/Load

**Implementacja**

- Dodać deterministycznego przeciwnika patrolującego, reakcję na ścianę/krawędź, obrażenia kontaktowe, pokonywanie przez stomp i stabilną kolejność zdarzeń.
- Połączyć przełącznik, flagę świata, bramę i wyjście z poziomu.
- Dodać aktywację checkpointu i wersjonowany Save/Load wymaganego postępu.
- Obsłużyć uszkodzony zapis i niezgodną wersję bez awarii.

**Odbiór**

- Gracz może aktywować przełącznik, otworzyć bramę i ukończyć poziom.
- Interakcje przeciwnika i respawn przywracają poprawny deterministyczny stan.
- Restart i wczytanie przywracają dokładnie udokumentowany stan checkpointu/postępu.
- Przechodzą testy replay, granic przeciwnika, kolejności celu, round-trip zapisu i uszkodzonego zapisu.

### Etap 4 z 6 — Oprawa i workflow od edytora do gry

**Implementacja**

- Zastąpić tymczasową grafikę/audio spójnym małym zestawem zasobów.
- Uzupełnić animacje, dźwięki, opcjonalną muzykę, HUD oraz oprawę startu/ukończenia/porażki.
- Zbudować końcową mapę przez workflow edytora i udokumentować każdą ręczną konfigurację po stronie gry.
- Dodać własne narzędzie edytora tylko wtedy, gdy istniejące narzędzia okażą się niewystarczające dla powtarzalnego zadania.

**Odbiór**

- Cały poziom jest czytelny i grywalny bez overlayów deweloperskich.
- Grafika i audio mają udokumentowane pochodzenie oraz warunki redystrybucji kompatybilne z GPL.
- Udokumentowana trasa od edytora do archiwum odtwarza grę bez ręcznej edycji wygenerowanych danych.
- Wszystkie wymagane triggery i referencje gameplayu zachowują się po zapisie/ponownym wczytaniu.

### Etap 5 z 6 — Pipeline produkcyjny, balans i odporność

**Implementacja**

- Dodać manifest demo, wersjonowane archiwum produkcyjne i graficzny cel Release bez edytora.
- Dostroić ruch, rozmieszczenie przeciwników i checkpointów oraz trudność poziomu przez pełne przechodzenie gry.
- Dodać testy ścieżek negatywnych, pojemności, cyklu życia, replay i spakowanych zasobów.
- Mierzyć czasy klatki/symulacji i pamięć na komputerze deweloperskim; badać regresje zamiast deklarować uniwersalną wydajność.

**Odbiór**

- Release działa z archiwum zasobów bez edytora, hot-reloadu i luźnych zasobów deweloperskich.
- Grę można wielokrotnie ukończyć, zrestartować, wczytać i zamknąć bez niepoprawnego stanu.
- Testy headless gameplayu i produkcji przechodzą lokalnie oraz w CI na MSVC, GCC i Clang.
- Lokalny test dymny graficznej rozgrywki przechodzi; CI nie jest przedstawiane jako dowód interakcji graficznej.

### Etap 6 z 6 — Odbiór końcowy, dokumentacja i wydanie

**Implementacja**

- Przeprowadzić przegląd dokumentacji w świeżej sesji i czysty rebuild.
- Uzupełnić dwujęzyczną dokumentację sterowania, buildu/uruchomienia, gameplayu, licencji zasobów, architektury, formatu zapisu i rozwiązywania problemów.
- Zapisać dowody weryfikacji, znane ograniczenia, końcowe hashe commitów i pliki wydania.
- Opublikować osobno wersjonowane wydanie demo po akceptacji użytkownika.

**Odbiór**

- Nowy użytkownik może zbudować i uruchomić grę wyłącznie na podstawie dokumentacji repozytorium.
- Sterowanie, cel, działanie checkpointu i znane ograniczenia są jasno opisane.
- Nie pozostają nieudokumentowane nazwy publicznego API ani uszkodzone lokalne odnośniki dokumentacji.
- Użytkownik akceptuje grywalny rezultat przed oznaczeniem kamienia milowego jako ukończonego.

## 5. Wymagana weryfikacja każdego etapu

1. Zbudować i uruchomić istotne testy lokalnie przy użyciu `vs2022-debug`.
2. Uruchomić istotne kontrole Release/produkcji bez edytora przy użyciu `vs2022-release` lub odpowiednika demo.
3. Zachować wszystkie istniejące testy silnika i pierwotny automatyczny vertical slice.
4. Dodać deterministyczne pokrycie regresyjne headless dla nowego gameplayu.
5. Rozdzielać dowody automatyczne/headless od ręcznych testów graficznej rozgrywki.
6. Aktualizować dokumentację angielską i polską oraz oba pliki pamięci projektu.
7. Commitować i wysyłać zaakceptowany przyrost; sprawdzać GitHub Actions na MSVC, GCC i Clang.
8. Ogłaszać **„Etap X z 6 — nazwa”** i pytać o zgodę przed rozpoczęciem kolejnego etapu.

## 6. Końcowa definicja ukończenia

Kamień milowy jest ukończony, gdy użytkownik może uruchomić spakowaną grę, przejść poziom na klawiaturze, wejść w interakcję z przeciwnikiem i celem, dotrzeć do wyjścia, zrestartować grę i przywrócić checkpoint oraz powtórzyć ten proces bez narzędzi deweloperskich. Te same reguły gameplayu muszą mieć deterministyczne pokrycie automatyczne, a pakiet produkcyjny musi działać bez edytora i zasobów deweloperskich.
