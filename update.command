#!/bin/bash
set -eu
cd "$(dirname "$0")"
target="${1:-$HOME/Desktop/Programming/Cpp/AshenCrowns}"
if [[ ! -f "$target/src/civic.cpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 1.1.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 1.1. Укажите его папку первым аргументом."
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
    data/legacy.json
    docs/GAMEPLAY.ru.md
    screenshots/annals.png
    screenshots/banquet.png
    screenshots/contest.png
    screenshots/coronation.png
    screenshots/family.png
    screenshots/genealogy.png
    screenshots/houses.png
    screenshots/map.png
    screenshots/menu.png
    screenshots/throne.png
    screenshots/wedding.png
    src/army.inc
    src/blood.cpp
    src/blood.hpp
    src/campaign.cpp
    src/campaign.hpp
    src/court.inc
    src/dynasty.inc
    src/effigy.inc
    src/field.hpp
    src/legacy.inc
    src/lineage.cpp
    src/main.cpp
    src/palace.inc
    src/realms.cpp
    src/save.cpp
    src/sound.inc
    src/throne.inc
    tests/blood.cpp
    tests/siege-v10.json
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
