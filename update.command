#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/faith.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 1.6.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 1.6. Укажите его папку первым аргументом."
    exit 1
fi
target=$(cd "$target" && pwd -P)
cd "$(dirname "$0")"
if [[ "$target" == "$(pwd -P)" ]]; then
    echo "Для запуска этой копии выполните bash play.command"
    exit 1
fi
files=(
    .gitignore
    CMakeLists.txt
    README.md
    assets/models/lantern.mtl
    assets/models/lantern.obj
    assets/models/standard.bin
    assets/models/standard.gltf
    assets/models/sun.png
    assets/sound/boot.wav
    assets/sound/gallop.wav
    assets/sound/journey.wav
    assets/sound/steel.wav
    data/hero.json
    docs/BENCHMARK.ru.md
    docs/GAMEPLAY.ru.md
    screenshots/audio.png
    screenshots/front.png
    screenshots/hero.png
    screenshots/inn.png
    screenshots/lists.png
    screenshots/menu.png
    screenshots/rider.png
    screenshots/satchel.png
    screenshots/talk.png
    src/adventure.cpp
    src/adventure.hpp
    src/avatar.inc
    src/battlefield.inc
    src/campaign.cpp
    src/campaign.hpp
    src/field.hpp
    src/hero_ui.inc
    src/lineage.cpp
    src/main.cpp
    src/mesh.cpp
    src/mesh.hpp
    src/music.hpp
    src/palace.inc
    src/save.cpp
    src/sound.inc
    src/tactical.inc
    src/walk.inc
    tests/century.cpp
    tests/convoy-v15.json
    tests/hero.cpp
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
