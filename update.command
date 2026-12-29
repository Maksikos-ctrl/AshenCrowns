#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 2.3.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 2.3. Укажите его папку первым аргументом."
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
    assets/sound/spray.wav
    assets/sound/tides.wav
    docs/BENCHMARK.ru.md
    docs/ENGINE.ru.md
    docs/GAMEPLAY.ru.md
    docs/RELEASE.ru.md
    docs/results/2.4/alltests.txt
    docs/results/2.4/drills.txt
    docs/results/2.4/dummy.txt
    docs/results/2.4/film.txt
    docs/results/2.4/gl.txt
    docs/results/2.4/landtest.txt
    docs/results/2.4/ports-before.txt
    docs/results/2.4/ports.txt
    docs/results/2.4/ride-gl.txt
    docs/results/2.4/ride-sdl.txt
    docs/results/2.4/seatest.txt
    docs/results/2.4/sim123_6_rider_300.txt
    docs/results/2.4/sim123_6_rider_500.txt
    docs/results/2.4/sim131_10_rider_300.txt
    docs/results/2.4/sim131_10_rider_500.txt
    docs/results/2.4/sim158_6.txt
    docs/results/2.4/sim158_6_rider_300.txt
    docs/results/2.4/sim15_10_rider_500.txt
    docs/results/2.4/sim2026_10.txt
    docs/results/2.4/sim2026_10_rider_300.txt
    docs/results/2.4/sim29_6_rider_500.txt
    docs/results/2.4/sim421_0_rider.txt
    docs/results/2.4/sim421_0_rider_300.txt
    docs/results/2.4/sim421_0_rider_500.txt
    docs/results/2.4/sim442_6_rider_500.txt
    docs/results/2.4/sim847_0.txt
    docs/results/2.4/sim847_0_rider.txt
    docs/results/2.4/sim847_0_rider_300.txt
    docs/results/2.4/sim847_0_rider_500.txt
    docs/results/2.4/soak.txt
    docs/results/2.4/water-gl-0.txt
    docs/results/2.4/water-gl-10.txt
    docs/results/2.4/water-gl-100.txt
    docs/results/2.4/water-gl-25.txt
    docs/results/2.4/water-gl-50.txt
    docs/results/2.4/water-sdl-0.txt
    docs/results/2.4/water-sdl-10.txt
    docs/results/2.4/water-sdl-100.txt
    docs/results/2.4/water-sdl-25.txt
    docs/results/2.4/water-sdl-50.txt
    screenshots/assembly.png
    screenshots/beach.png
    screenshots/cabin.png
    screenshots/census.png
    screenshots/charter.png
    screenshots/chest24.png
    screenshots/crewen.png
    screenshots/deck.png
    screenshots/diet_sk.png
    screenshots/grapple24.png
    screenshots/hall3.png
    screenshots/indicators.png
    screenshots/laws_en.png
    screenshots/line24.png
    screenshots/map.png
    screenshots/menu.png
    screenshots/ocean1.png
    screenshots/ocean2.png
    screenshots/ocean3.png
    screenshots/ocean4.png
    screenshots/ocean5.png
    screenshots/riders22.png
    screenshots/schools.png
    screenshots/ships100.png
    screenshots/siege22.png
    screenshots/squall24.png
    screenshots/treaty.png
    screenshots/wind.png
    screenshots/yardsk.png
    src/ashen.hpp
    src/bluewater.inc
    src/campaign.cpp
    src/campaign.hpp
    src/crown.inc
    src/diet.inc
    src/economy.cpp
    src/faith.cpp
    src/field.hpp
    src/horizon.cpp
    src/horizon.hpp
    src/main.cpp
    src/music.hpp
    src/palace.inc
    src/save.cpp
    src/seascape.inc
    src/sound.inc
    src/stream.cpp
    src/voyage.inc
    tests/century.cpp
    tests/maritime.cpp
    tests/nations.cpp
    tests/parliament22.json
    tests/passage.cpp
    tools/port_check.cpp
    tools/trailer.cpp
    tools/water_check.cpp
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
