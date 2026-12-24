#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/commerce.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 1.4.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 1.4. Укажите его папку первым аргументом."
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
    assets/sound/bell.wav
    assets/sound/charts.wav
    assets/sound/rigging.wav
    data/sea.json
    docs/BENCHMARK.ru.md
    docs/GAMEPLAY.ru.md
    screenshots/aftermath.png
    screenshots/archipelago.png
    screenshots/armada.png
    screenshots/audio.png
    screenshots/broadside.png
    screenshots/dock.png
    screenshots/menu.png
    src/admiralty.inc
    src/campaign.cpp
    src/campaign.hpp
    src/field.hpp
    src/main.cpp
    src/music.hpp
    src/ocean_gl.hpp
    src/palace.inc
    src/save.cpp
    src/sea.cpp
    src/sea.hpp
    src/seascape.inc
    src/sound.inc
    tests/century.cpp
    tests/freight-v13.json
    tests/sea.cpp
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
