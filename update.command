#!/bin/bash
set -eu
cd "$(dirname "$0")"
target="${1:-$HOME/Desktop/Programming/Cpp/AshenCrowns}"
if [[ ! -f "$target/src/borough.cpp" || ! -f "$target/data/buildings.json" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -q 'project(AshenCrowns' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 0.8. Укажите его папку первым аргументом."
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
    docs/GAMEPLAY.ru.md
    play-windows.cmd
    screenshots/accounts.png
    screenshots/armies.png
    screenshots/army.png
    screenshots/attack.png
    screenshots/battle.png
    screenshots/budget.png
    screenshots/caravan.png
    screenshots/council09.png
    screenshots/event.png
    screenshots/front.png
    screenshots/frost.png
    screenshots/home.png
    screenshots/incoming.png
    screenshots/losses.png
    screenshots/map.png
    screenshots/march.png
    screenshots/melee.png
    screenshots/menu.png
    screenshots/ruler.png
    screenshots/siege.png
    screenshots/steppe.png
    screenshots/succession.png
    screenshots/terrain.png
    screenshots/town.png
    screenshots/treaty.png
    screenshots/troops0.png
    screenshots/troops1.png
    screenshots/troops2.png
    screenshots/troops3.png
    screenshots/troops4.png
    screenshots/troops5.png
    screenshots/war.png
    screenshots/winter.png
    src/army.inc
    src/campaign.cpp
    src/campaign.hpp
    src/field.hpp
    src/main.cpp
    src/march.cpp
    src/palace.inc
    src/realms.cpp
    src/save.cpp
    src/siege.inc
    src/tactical.inc
    src/warfare.cpp
    tests/warfare.cpp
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
