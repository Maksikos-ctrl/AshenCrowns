#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 2.4.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 2.4. Укажите его папку первым аргументом."
    exit 1
fi
target=$(cd "$target" && pwd -P)
cd "$(dirname "$0")"
if [[ "$target" == "$(pwd -P)" ]]; then
    echo "Для запуска этой копии выполните bash play.command"
    exit 1
fi
files=(
    CMakeLists.txt
    README.md
    assets/sound/leaf.wav
    assets/sound/quill.wav
    assets/sound/vault.wav
    data/legends.json
    data/reborn.txt
    data/replies.json
    docs/BENCHMARK.ru.md
    docs/ENGINE.ru.md
    docs/GAMEPLAY.ru.md
    docs/RELEASE.ru.md
    docs/results/2.5/alltests.txt
    docs/results/2.5/baseline-ride-gl.txt
    docs/results/2.5/baseline-ride-sdl.txt
    docs/results/2.5/baseline-water-gl-0.txt
    docs/results/2.5/baseline-water-gl-10.txt
    docs/results/2.5/baseline-water-gl-100.txt
    docs/results/2.5/baseline-water-gl-25.txt
    docs/results/2.5/baseline-water-gl-50.txt
    docs/results/2.5/baseline-water-sdl-0.txt
    docs/results/2.5/baseline-water-sdl-10.txt
    docs/results/2.5/baseline-water-sdl-100.txt
    docs/results/2.5/baseline-water-sdl-25.txt
    docs/results/2.5/baseline-water-sdl-50.txt
    docs/results/2.5/catalog.txt
    docs/results/2.5/drills.txt
    docs/results/2.5/dummy.txt
    docs/results/2.5/film.txt
    docs/results/2.5/gl.txt
    docs/results/2.5/landtest.txt
    docs/results/2.5/legtest.txt
    docs/results/2.5/linkfinal.txt
    docs/results/2.5/long25.txt
    docs/results/2.5/movie2.txt
    docs/results/2.5/repeats.txt
    docs/results/2.5/ride-gl.txt
    docs/results/2.5/ride-sdl.txt
    docs/results/2.5/seatest.txt
    docs/results/2.5/sim123_6_rider_300.txt
    docs/results/2.5/sim123_6_rider_500.txt
    docs/results/2.5/sim131_10_rider_300.txt
    docs/results/2.5/sim131_10_rider_500.txt
    docs/results/2.5/sim158_6.txt
    docs/results/2.5/sim158_6_rider_300.txt
    docs/results/2.5/sim15_10_rider_500.txt
    docs/results/2.5/sim2026_10.txt
    docs/results/2.5/sim2026_10_rider_300.txt
    docs/results/2.5/sim29_6_rider_500.txt
    docs/results/2.5/sim421_0_rider.txt
    docs/results/2.5/sim421_0_rider_300.txt
    docs/results/2.5/sim421_0_rider_500.txt
    docs/results/2.5/sim442_6_rider_500.txt
    docs/results/2.5/sim847_0.txt
    docs/results/2.5/sim847_0_rider.txt
    docs/results/2.5/sim847_0_rider_300.txt
    docs/results/2.5/sim847_0_rider_500.txt
    docs/results/2.5/soak.txt
    docs/results/2.5/water-gl-0.txt
    docs/results/2.5/water-gl-10.txt
    docs/results/2.5/water-gl-100.txt
    docs/results/2.5/water-gl-25.txt
    docs/results/2.5/water-gl-50.txt
    docs/results/2.5/water-sdl-0.txt
    docs/results/2.5/water-sdl-10.txt
    docs/results/2.5/water-sdl-100.txt
    docs/results/2.5/water-sdl-25.txt
    docs/results/2.5/water-sdl-50.txt
    screenshots/alrik25.png
    screenshots/alrik_sk25.png
    screenshots/armada.png
    screenshots/assembly.png
    screenshots/avenue.png
    screenshots/beach.png
    screenshots/broadside.png
    screenshots/cabin.png
    screenshots/census.png
    screenshots/charter.png
    screenshots/chronicle25.png
    screenshots/contract_en25.png
    screenshots/contracts25.png
    screenshots/cradle25.png
    screenshots/deck.png
    screenshots/desk25.png
    screenshots/diet_sk.png
    screenshots/engine.png
    screenshots/evening.png
    screenshots/front.png
    screenshots/global.png
    screenshots/guardian25.png
    screenshots/hall3.png
    screenshots/indicators.png
    screenshots/laws_en.png
    screenshots/lists.png
    screenshots/map.png
    screenshots/mass.png
    screenshots/maze25.png
    screenshots/menu.png
    screenshots/plan.png
    screenshots/ranks.png
    screenshots/relics25.png
    screenshots/ride21.png
    screenshots/riders22.png
    screenshots/sail25.png
    screenshots/schools.png
    screenshots/settings.png
    screenshots/ships100.png
    screenshots/siege.png
    screenshots/siege22.png
    screenshots/stories25.png
    screenshots/tent.png
    screenshots/trade25.png
    screenshots/treaty.png
    screenshots/valley.png
    screenshots/wind.png
    screenshots/workshop.png
    src/adventure.cpp
    src/bluewater.inc
    src/campaign.cpp
    src/campaign.hpp
    src/crown.inc
    src/cutscene.inc
    src/diet.inc
    src/field.hpp
    src/horizon.cpp
    src/journal.inc
    src/legends.cpp
    src/legends.hpp
    src/main.cpp
    src/music.hpp
    src/ocean_gl.hpp
    src/palace.inc
    src/save.cpp
    src/sound.inc
    src/valley.inc
    src/voyage.inc
    src/weather.inc
    tests/legends.cpp
    tests/passage.cpp
    tests/ruin_path.hpp
    tests/tides23.json
    tools/check_catalog.py
    tools/chronicle_soak.cpp
    tools/compare_frames.py
    tools/trailer.cpp
    update.command
)
for tool in cmake ctest; do
    command -v "$tool" >/dev/null || { echo "Не найден $tool. В macOS выполните brew install cmake sdl2"; exit 1; }
done
for folder in src assets assets/models assets/sound data tests screenshots docs tools build; do
    if [[ -L "$target/$folder" ]]; then echo "Символическая ссылка в проекте $folder"; exit 1; fi
done
for f in "${files[@]}"; do
    test -f "$f" || { echo "Не найден файл обновления $f"; exit 1; }
    if [[ -L "$target/$f" || -L "$target/$(dirname "$f")" || -d "$target/$f" ]]; then
        echo "Не удалось безопасно заменить $f"
        exit 1
    fi
done
backup=$(mktemp -d "$target.backup.XXXXXX")
echo "Резервная копия заменяемых файлов: $backup"
for f in "${files[@]}"; do
    mkdir -p "$target/$(dirname "$f")" "$backup/$(dirname "$f")"
    if [[ -f "$target/$f" ]]; then cp -p "$target/$f" "$backup/$f"; fi
done
for f in "${files[@]}"; do cp -p "$f" "$target/$f"; done
cd "$target"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
if [[ "${2:-}" != --test-only ]]; then exec ./build/AshenCrowns; fi
