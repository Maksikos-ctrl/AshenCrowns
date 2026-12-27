#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 2.0.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 2.0. Укажите его папку первым аргументом."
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
    assets/sound/brook.wav
    assets/sound/wilds.wav
    data/reborn.txt
    docs/BENCHMARK.ru.md
    docs/ENGINE.ru.md
    docs/GAMEPLAY.ru.md
    docs/RELEASE.ru.md
    docs/results/2.1/display.txt
    docs/results/2.1/dummy.txt
    docs/results/2.1/finaltests.txt
    docs/results/2.1/gl.txt
    docs/results/2.1/gl21.txt
    docs/results/2.1/journey.txt
    docs/results/2.1/loadtest.txt
    docs/results/2.1/ride_gl.txt
    docs/results/2.1/ride_sdl.txt
    docs/results/2.1/sim123_6_rider_300.txt
    docs/results/2.1/sim123_6_rider_500.txt
    docs/results/2.1/sim131_10_rider_300.txt
    docs/results/2.1/sim131_10_rider_500.txt
    docs/results/2.1/sim158_6.txt
    docs/results/2.1/sim158_6_rider_300.txt
    docs/results/2.1/sim15_10_rider_500.txt
    docs/results/2.1/sim2026_10.txt
    docs/results/2.1/sim2026_10_rider_300.txt
    docs/results/2.1/sim29_6_rider_500.txt
    docs/results/2.1/sim421_0_rider_500.txt
    docs/results/2.1/sim442_6_rider_500.txt
    docs/results/2.1/sim847_0.txt
    docs/results/2.1/sim847_0_rider.txt
    docs/results/2.1/sim847_0_rider_300.txt
    docs/results/2.1/sim847_0_rider_500.txt
    docs/results/2.1/soaklog.txt
    docs/results/2.1/sw21.txt
    screenshots/dusk.png
    screenshots/ford.png
    screenshots/grotto.png
    screenshots/map.png
    screenshots/meet.png
    screenshots/menu.png
    screenshots/night21.png
    screenshots/resident.png
    screenshots/return21.png
    screenshots/ride21.png
    screenshots/settings.png
    screenshots/tent.png
    screenshots/valley.png
    screenshots/watch.png
    src/ashen.hpp
    src/campaign.hpp
    src/crown.inc
    src/discovery.cpp
    src/field.hpp
    src/living.cpp
    src/living.hpp
    src/main.cpp
    src/music.hpp
    src/ocean_gl.hpp
    src/palace.inc
    src/reborn_ui.inc
    src/save.cpp
    src/sound.inc
    src/stream.cpp
    src/trek.inc
    src/valley.inc
    tests/first19.json
    tests/living21.cpp
    tools/display_check.cpp
    tools/ride_check.cpp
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
