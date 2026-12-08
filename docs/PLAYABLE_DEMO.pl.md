# Lantern Run — grywalne demo

**English:** [PLAYABLE_DEMO.md](PLAYABLE_DEMO.md)

Lantern Run to krótka graficzna platformówka zbudowana na Hybrid Human AI 2D. Uzupełnia, a nie zastępuje, pierwotny automatyczny vertical slice w `game/demo.c`.

## Lokalne uruchomienie w Windows

Po skonfigurowaniu Visual Studio 2022 Build Tools i CMake uruchom:

```bat
cmake --workflow --preset vs2022-platformer-release
play_demo.bat
```

`play_demo.bat` uruchamia plik wykonywalny Release ze spakowanym archiwum zasobów. Edytor, Python ani luźne zasoby deweloperskie nie są potrzebne podczas uruchomienia.

Uruchomienie deweloperskie z luźnymi zasobami:

```bat
cmake --workflow --preset vs2022-debug
build\vs2022-debug\Debug\engine_platformer.exe
```

Polecenia graficzne należy uruchamiać z głównego katalogu repozytorium.

## Sterowanie

| Klawisz | Działanie |
|---|---|
| A/D lub Lewo/Prawo | Ruch |
| Spacja, W lub Góra | Skok; wcześniejsze puszczenie skraca skok |
| E | Aktywacja przełącznika przy bramie |
| F5 | Zapis aktualnego checkpointu/postępu |
| F9 | Wczytanie zapisanego checkpointu/postępu |
| R | Restart poziomu od początku |
| Esc | Wyjście |

## Cel

Przekrocz kolce, unikaj patrolującego przeciwnika lub skocz na niego, przejdź przez checkpoint, aktywuj czerwony przełącznik klawiszem E, przejdź przez otwartą bramę i dotrzyj do zielonej flagi wyjścia. Kontakt z kolcami lub przeciwnikiem z boku przenosi gracza do ostatniego checkpointu.

Checkpoint zapisuje się automatycznie. Wersjonowany zapis zawiera aktywację checkpointu, postęp przełącznika/bramy i informację, czy przeciwnik jest aktywny. Niepoprawny lub uszkodzony zapis jest ignorowany bez awarii; gra zachowuje poprawny bieżący stan.

## Build i pipeline zasobów

- `game/platformer/platformer.c` zawiera wspólny gameplay o stałym ticku i nie zależy od Raylib.
- `tools_cli/engine_platformer.c` zapewnia aplikację graficzną, kamerę, rendering, dźwięk, skróty zapisu i cykl życia okna.
- `tools_cli/test_platformer_headless.c` sprawdza deterministyczny replay, pełne przejście bota bez śmierci, skok, stomp, przełącznik/bramę, ukończenie, Save/Load checkpointu i odrzucenie uszkodzonego zapisu.
- `assets/platformer/maps/level01.json` korzysta z formatu tilemapy silnika. Pozycje znaczników gameplayu opisują nazwane stałe w `platformer.c`.
- `assets/platformer.manifest` definiuje archiwum produkcyjne. Oryginalne zasoby proceduralne i ich licencję opisuje `assets/platformer/LICENSE.md`.
- `tools/generate_platformer_assets.py` odtwarza mapę i zasoby; regeneracja jest opcjonalna i wymaga Pillow.

Ręczne polecenia produkcyjne:

```sh
cmake --build --preset vs2022-platformer-release
build/vs2022-platformer-release/Release/engine_pack assets/platformer.manifest build/vs2022-platformer-release/platformer.hha
build/vs2022-platformer-release/Release/engine_platformer --pack build/vs2022-platformer-release/platformer.hha
```

## Weryfikacja i ograniczenia

Workflow Debug i Release platformówki wykonują trzy skoncentrowane testy demo oprócz wybranych istniejących kontroli. Lokalne testy dymne uruchomiono graficznie w obu konfiguracjach, w tym Release z archiwum. Dowody automatyczne/headless nie zastępują odbioru rozgrywki przez człowieka.

Aktualny zakres to jeden poziom, klawiatura, jeden typ przeciwnika, jeden checkpoint i minimalny HUD. Nie ma obsługi gamepada, muzyki, złożonego menu ani progresji wielu poziomów.
