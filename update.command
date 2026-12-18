#!/bin/bash
set -eu
cd "$(dirname "$0")"
target="${1:-$HOME/Desktop/Programming/Cpp/AshenCrowns}"
if [[ ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 1.0.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 1.0. Укажите его папку первым аргументом."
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
    screenshots/accounts.png
    screenshots/armies.png
    screenshots/army.png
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
    screenshots/attack.png
    screenshots/audio.png
    screenshots/battle.png
    screenshots/blizzard.png
    screenshots/borough.png
    screenshots/budget.png
    screenshots/capture.png
    screenshots/caravan.png
    screenshots/coast.png
    screenshots/council.png
    screenshots/council09.png
    screenshots/event.png
    screenshots/extension.png
    screenshots/fair.png
    screenshots/family.png
    screenshots/foreign.png
    screenshots/front.png
    screenshots/frost.png
    screenshots/hall.png
    screenshots/hamlet.png
    screenshots/health.png
    screenshots/home.png
    screenshots/houses.png
    screenshots/incoming.png
    screenshots/lanterns.png
    screenshots/letters.png
    screenshots/losses.png
    screenshots/map.png
    screenshots/march.png
    screenshots/melee.png
    screenshots/menu.png
    screenshots/night.png
    screenshots/quarter.png
    screenshots/ruler.png
    screenshots/siege.png
    screenshots/sites.png
    screenshots/south.png
    screenshots/square-night.png
    screenshots/start.png
    screenshots/steppe.png
    screenshots/succession.png
    screenshots/tempest.png
    screenshots/terrain.png
    screenshots/town.png
    screenshots/treaty.png
    screenshots/troops0.png
    screenshots/troops1.png
    screenshots/troops2.png
    screenshots/troops3.png
    screenshots/troops4.png
    screenshots/troops5.png
    screenshots/unrest.png
    screenshots/village.png
    screenshots/war.png
    screenshots/winter.png
    src/army.inc
    src/atlas.inc
    src/borough.cpp
    src/campaign.cpp
    src/campaign.hpp
    src/civic.cpp
    src/civic.hpp
    src/court.inc
    src/economy.cpp
    src/field.hpp
    src/landmarks.inc
    src/lanterns.inc
    src/lineage.cpp
    src/main.cpp
    src/palace.inc
    src/planner.inc
    src/quarter.inc
    src/save.cpp
    src/settlement.inc
    src/sound.inc
    src/streets.inc
    src/townhall.inc
    src/weather.inc
    tests/living.cpp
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
