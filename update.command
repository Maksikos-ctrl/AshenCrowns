#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 2.1.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 2.1. Укажите его папку первым аргументом."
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
    assets/sound/honor.wav
    docs/BENCHMARK.ru.md
    docs/ENGINE.ru.md
    docs/GAMEPLAY.ru.md
    docs/RELEASE.ru.md
    docs/results/2.2/arenaafter.txt
    docs/results/2.2/arenalog.txt
    docs/results/2.2/busy/field-gl-1000.txt
    docs/results/2.2/busy/field-gl-2000.txt
    docs/results/2.2/busy/field-gl-500.txt
    docs/results/2.2/busy/field-gl-5000.txt
    docs/results/2.2/busy/field-sdl-1000.txt
    docs/results/2.2/busy/field-sdl-2000.txt
    docs/results/2.2/busy/field-sdl-500.txt
    docs/results/2.2/busy/field-sdl-5000.txt
    docs/results/2.2/busy/ride-gl.txt
    docs/results/2.2/busy/ride-sdl.txt
    docs/results/2.2/dummy.txt
    docs/results/2.2/field-gl-1000.txt
    docs/results/2.2/field-gl-2000.txt
    docs/results/2.2/field-gl-500.txt
    docs/results/2.2/field-gl-5000.txt
    docs/results/2.2/field-sdl-1000.txt
    docs/results/2.2/field-sdl-2000.txt
    docs/results/2.2/field-sdl-500.txt
    docs/results/2.2/field-sdl-5000.txt
    docs/results/2.2/film.txt
    docs/results/2.2/finaltests.txt
    docs/results/2.2/gl.txt
    docs/results/2.2/loadtest.txt
    docs/results/2.2/ride-gl.txt
    docs/results/2.2/ride-sdl.txt
    docs/results/2.2/sim123_6_rider_300.txt
    docs/results/2.2/sim123_6_rider_500.txt
    docs/results/2.2/sim131_10_rider_300.txt
    docs/results/2.2/sim131_10_rider_500.txt
    docs/results/2.2/sim158_6.txt
    docs/results/2.2/sim158_6_rider_300.txt
    docs/results/2.2/sim15_10_rider_500.txt
    docs/results/2.2/sim2026_10.txt
    docs/results/2.2/sim2026_10_rider_300.txt
    docs/results/2.2/sim29_6_rider_500.txt
    docs/results/2.2/sim421_0_rider_100.txt
    docs/results/2.2/sim421_0_rider_300.txt
    docs/results/2.2/sim421_0_rider_500.txt
    docs/results/2.2/sim442_6_rider_500.txt
    docs/results/2.2/sim847_0.txt
    docs/results/2.2/sim847_0_rider.txt
    docs/results/2.2/sim847_0_rider_300.txt
    docs/results/2.2/sim847_0_rider_500.txt
    docs/results/2.2/soaklog.txt
    docs/results/2.2/steel.txt
    screenshots/armory.png
    screenshots/army22.png
    screenshots/bolts.png
    screenshots/combo.png
    screenshots/engine.png
    screenshots/flame.png
    screenshots/forge.png
    screenshots/front.png
    screenshots/joust.png
    screenshots/lists.png
    screenshots/map.png
    screenshots/mass.png
    screenshots/melee22.png
    screenshots/menu.png
    screenshots/parry.png
    screenshots/ranks.png
    screenshots/riders22.png
    screenshots/siege.png
    screenshots/siege22.png
    screenshots/streets22.png
    src/adventure.cpp
    src/armory.inc
    src/avatar.inc
    src/battlefield.inc
    src/campaign.hpp
    src/command.cpp
    src/command.hpp
    src/crown.inc
    src/hero_ui.inc
    src/living.cpp
    src/main.cpp
    src/marshal.inc
    src/music.hpp
    src/palace.inc
    src/save.cpp
    src/siege.inc
    src/sound.inc
    src/steel.cpp
    src/steel.hpp
    src/stream.cpp
    src/walk.inc
    src/warfare.cpp
    tests/steel.cpp
    tests/trail20.json
    tools/arena_check.cpp
    tools/field_check.cpp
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
