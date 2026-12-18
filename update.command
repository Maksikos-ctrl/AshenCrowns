#!/bin/bash
set -eu
cd "$(dirname "$0")"
target="${1:-$HOME/Desktop/Programming/Cpp/AshenCrowns}"
if [[ ! -f "$target/src/warfare.cpp" || ! -f "$target/src/tactical.inc" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 0.9.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 0.9. Укажите его папку первым аргументом."
    exit 1
fi
target=$(cd "$target" && pwd -P)
if [[ "$target" == "$(pwd -P)" ]]; then
    echo "Для запуска этой копии выполните bash play.command"
    exit 1
fi
files=(
    CMakeLists.txt
    README.md
    assets/sound/arrow.wav
    assets/sound/banners.wav
    assets/sound/birds.wav
    assets/sound/breach.wav
    assets/sound/click.wav
    assets/sound/defeat.wav
    assets/sound/frost.wav
    assets/sound/hearth.wav
    assets/sound/iron0.wav
    assets/sound/iron1.wav
    assets/sound/iron2.wav
    assets/sound/rain.wav
    assets/sound/ram.wav
    assets/sound/signal.wav
    assets/sound/step.wav
    assets/sound/surf.wav
    assets/sound/thunder.wav
    assets/sound/victory.wav
    assets/sound/wind.wav
    docs/GAMEPLAY.ru.md
    screenshots/atlas0.png
    screenshots/atlas1.png
    screenshots/atlas10.png
    screenshots/atlas11.png
    screenshots/atlas2.png
    screenshots/atlas3.png
    screenshots/atlas4.png
    screenshots/atlas5.png
    screenshots/atlas6.png
    screenshots/atlas7.png
    screenshots/atlas8.png
    screenshots/atlas9.png
    screenshots/audio.png
    screenshots/battle.png
    screenshots/blizzard.png
    screenshots/borough.png
    screenshots/capture.png
    screenshots/coast.png
    screenshots/extension.png
    screenshots/front.png
    screenshots/home.png
    screenshots/melee.png
    screenshots/menu.png
    screenshots/quarter.png
    screenshots/siege.png
    screenshots/sites.png
    screenshots/south.png
    screenshots/steppe.png
    screenshots/tempest.png
    screenshots/troops0.png
    screenshots/troops1.png
    screenshots/troops2.png
    screenshots/troops3.png
    screenshots/troops4.png
    screenshots/troops5.png
    screenshots/village.png
    screenshots/winter.png
    src/atlas.inc
    src/campaign.hpp
    src/field.hpp
    src/landmarks.inc
    src/legacy.inc
    src/lineage.cpp
    src/main.cpp
    src/music.hpp
    src/palace.inc
    src/paths.hpp
    src/save.cpp
    src/settlement.inc
    src/sound.inc
    src/warfare.cpp
    src/weather.inc
    tests/sound.cpp
    tools/score.py
    update.command
)
for tool in cmake ctest; do
    command -v "$tool" >/dev/null || { echo "Не найден $tool. В macOS выполните brew install cmake sdl2"; exit 1; }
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
