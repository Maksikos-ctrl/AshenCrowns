#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 2.2.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 2.2. Укажите его папку первым аргументом."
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
    assets/sound/council.wav
    assets/sound/gavel.wav
    data/laws.json
    docs/BENCHMARK.ru.md
    docs/ENGINE.ru.md
    docs/GAMEPLAY.ru.md
    docs/RELEASE.ru.md
    docs/results/2.3/alltests.txt
    docs/results/2.3/demo-29.txt
    docs/results/2.3/demo-442.txt
    docs/results/2.3/demo-847.txt
    docs/results/2.3/dummy.txt
    docs/results/2.3/field-gl-1000.txt
    docs/results/2.3/field-gl-2000.txt
    docs/results/2.3/field-gl-500.txt
    docs/results/2.3/field-gl-5000.txt
    docs/results/2.3/field-sdl-1000.txt
    docs/results/2.3/field-sdl-2000.txt
    docs/results/2.3/field-sdl-500.txt
    docs/results/2.3/field-sdl-5000.txt
    docs/results/2.3/film.txt
    docs/results/2.3/gl.txt
    docs/results/2.3/loadtest.txt
    docs/results/2.3/nations.txt
    docs/results/2.3/ride-gl.txt
    docs/results/2.3/ride-sdl.txt
    docs/results/2.3/sim123_6_rider_300.txt
    docs/results/2.3/sim123_6_rider_500.txt
    docs/results/2.3/sim131_10_rider_300.txt
    docs/results/2.3/sim131_10_rider_500.txt
    docs/results/2.3/sim158_6.txt
    docs/results/2.3/sim158_6_rider_300.txt
    docs/results/2.3/sim15_10_rider_500.txt
    docs/results/2.3/sim2026_10.txt
    docs/results/2.3/sim2026_10_rider_300.txt
    docs/results/2.3/sim29_6_rider_500.txt
    docs/results/2.3/sim421_0_rider.txt
    docs/results/2.3/sim421_0_rider_300.txt
    docs/results/2.3/sim421_0_rider_500.txt
    docs/results/2.3/sim442_6_rider_500.txt
    docs/results/2.3/sim847_0.txt
    docs/results/2.3/sim847_0_rider.txt
    docs/results/2.3/sim847_0_rider_300.txt
    docs/results/2.3/sim847_0_rider_500.txt
    docs/results/2.3/soaklog.txt
    screenshots/army22.png
    screenshots/assembly.png
    screenshots/census.png
    screenshots/charter.png
    screenshots/diet_sk.png
    screenshots/hall0.png
    screenshots/hall1.png
    screenshots/hall2.png
    screenshots/hall3.png
    screenshots/hall4.png
    screenshots/hall5.png
    screenshots/hall6.png
    screenshots/laws_en.png
    screenshots/map.png
    screenshots/melee22.png
    screenshots/menu.png
    screenshots/people.png
    screenshots/schools.png
    screenshots/statistics.png
    screenshots/treaty.png
    src/campaign.cpp
    src/campaign.hpp
    src/crown.inc
    src/diet.inc
    src/field.hpp
    src/lineage.cpp
    src/main.cpp
    src/music.hpp
    src/nations.cpp
    src/nations.hpp
    src/palace.inc
    src/realms.cpp
    src/reborn.cpp
    src/save.cpp
    src/sea.cpp
    src/sound.inc
    src/steel.cpp
    src/stream.cpp
    src/throne.inc
    src/venues.inc
    tests/century.cpp
    tests/nations.cpp
    tests/steel21.json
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
