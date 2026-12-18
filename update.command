#!/bin/bash
set -eu
cd "$(dirname "$0")"
target="${1:-$HOME/Desktop/Programming/Cpp/AshenCrowns}"
if [[ ! -f "$target/src/lineage.cpp" || ! -f "$target/data/diseases.json" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -q 'project(AshenCrowns' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 0.7. Укажите его папку первым аргументом."
    exit 1
fi
target=$(cd "$target" && pwd -P)
if [[ "$target" == "$(pwd -P)" ]]; then
    echo "Для запуска этой копии выполните bash play.command"
    exit 1
fi
files=(
    CMakeLists.txt README.md docs/GAMEPLAY.ru.md .clang-format update.command
    data/buildings.json src/main.cpp src/campaign.cpp src/campaign.hpp src/field.hpp
    src/settlement.inc src/save.cpp src/court.inc src/palace.inc src/economy.cpp
    src/lineage.cpp src/borough.cpp src/borough.hpp src/quarter.inc src/planner.inc
    tests/borough.cpp screenshots/borough.png screenshots/extension.png screenshots/sites.png
    screenshots/quarter.png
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
