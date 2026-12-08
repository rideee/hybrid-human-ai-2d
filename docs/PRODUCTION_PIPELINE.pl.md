# Pipeline produkcyjny

**English:** [PRODUCTION_PIPELINE.md](PRODUCTION_PIPELINE.md)

## Dev i Release

Build deweloperski używa JSON i luźnych plików przez `asset_acquire`; `DEVELOPER=1` włącza hot-reload, GUI edytora, diagnostykę i testy. Release używa `DEVELOPER=0`, nie buduje Raylib/edytora i korzysta z `asset_acquire_packed`. `engine_game` przyjmuje wyłącznie `--pack`; nie wraca do zasobów roboczych.

## Od edycji do produkcji

1. Edytuj `assets/maps/demo.json` albo wyeksportuj z edytora zgodną mapę rdzenia. Uproszczony format zawiera `width`, `height`, `chunk_size`, `start`, `exit` i tablicę `tiles` wierszami.
2. Dodaj lub zmień linie `type|logical/path|source/path` w `assets/demo.manifest`. Typy: tekstura=1, audio=2, tileset=3, JSON=4.
3. Zbuduj i uruchom testy headless, pakowanie i vertical slice:

```sh
cmake -S . -B build-release -DENGINE_DEVELOPER=OFF -DENGINE_WITH_RAYLIB=OFF -DENGINE_BUILD_TESTS=ON
cmake --build build-release --target engine_game engine_pack --config Release
ctest --test-dir build-release -C Release -R "production_(pack|vertical_slice)" --output-on-failure
```

Dwa kroki CTest wykonują `engine_pack assets/demo.manifest demo.hha`, a następnie `engine_game --pack demo.hha`, który wypisuje raport JSON. Żaden wygenerowany plik nie wymaga ręcznych poprawek.

## Scenariusz referencyjny i pomiary

Gra sprawdza osiągalność mapy, a następnie wykonuje nagrane 180 ticków wejścia. Używa ECS, animacji LOOP i ONCE, kolizji AABB z podłogą, triggera wyjścia/flagi świata/zdarzenia, tekstury i PCM z archiwum, batchingu renderingu, miksowania audio oraz round-trip Save/Load.

Raport JSON zawiera zużycie pamięci trwałej i szczyt scratch, łączne czasy input/physics/systems/render, draw calls, kompilator, wersję silnika i wynik scenariusza. Czasy są pomiarami, a nie deterministycznymi wartościami ani uniwersalnymi obietnicami wydajności. CI wskazuje kompilator i system w nazwie zadania. Początkowe wyniki zachowano w [PERFORMANCE_STAGE11.pl.md](PERFORMANCE_STAGE11.pl.md); nie są one bazą do porównań między maszynami.
