#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/blood.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 1.2.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 1.2. Укажите его папку первым аргументом."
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
    assets/sound/hooves.wav
    assets/sound/masonry.wav
    assets/sound/rally.wav
    assets/sound/standards.wav
    data/legacy.json
    docs/BENCHMARK.ru.md
    docs/GAMEPLAY.ru.md
    screenshots/audio.png
    screenshots/battle.png
    screenshots/engine.png
    screenshots/front.png
    screenshots/losses.png
    screenshots/mass.png
    screenshots/menu.png
    screenshots/ranks.png
    screenshots/siege.png
    screenshots/staff.png
    src/army.inc
    src/battlefield.inc
    src/blood.cpp
    src/blood.hpp
    src/campaign.cpp
    src/campaign.hpp
    src/command.cpp
    src/command.hpp
    src/field.hpp
    src/knight.inc
    src/main.cpp
    src/march.cpp
    src/marshal.inc
    src/music.hpp
    src/palace.inc
    src/realms.cpp
    src/save.cpp
    src/siege.inc
    src/sound.inc
    src/tactical.inc
    src/warfare.cpp
    tests/command.cpp
    tests/siege-v11.json
    tests/sound.cpp
    tools/war_drums.py
    update.command
)
for tool in cmake ctest; do
    command -v "$tool" >/dev/null || { echo "Не найден $tool. В macOS выполните brew install cmake sdl2"; exit 1; }
done
for folder in src assets assets/sound data tests screenshots docs tools build; do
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
