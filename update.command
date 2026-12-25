#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 1.8.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 1.8. Укажите его папку первым аргументом."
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
    assets/sound/joinery.wav
    assets/sound/reign.wav
    data/reborn.txt
    docs/BENCHMARK.ru.md
    docs/GAMEPLAY.ru.md
    docs/results/display.txt
    docs/results/dummy.txt
    docs/results/extra123_6.txt
    docs/results/extra131_10.txt
    docs/results/extra158_6.txt
    docs/results/extra2026_10.txt
    docs/results/extra2026_6.txt
    docs/results/extra29_6.txt
    docs/results/extra420_10.txt
    docs/results/extra442_6.txt
    docs/results/extra741_6.txt
    docs/results/extra847_6.txt
    docs/results/finaltests.txt
    docs/results/gl.txt
    docs/results/gl19.txt
    docs/results/sim158_6.txt
    docs/results/sim2026_10.txt
    docs/results/sim847_0.txt
    docs/results/sim847_0_rider.txt
    docs/results/sim847_0_rider_300.txt
    docs/results/sw19.txt
    screenshots/aftermath.png
    screenshots/archipelago.png
    screenshots/armada.png
    screenshots/audio.png
    screenshots/avenue.png
    screenshots/broadside.png
    screenshots/camp.png
    screenshots/cathedral.png
    screenshots/clergy.png
    screenshots/contact.png
    screenshots/dock.png
    screenshots/evening.png
    screenshots/front.png
    screenshots/global.png
    screenshots/growth.png
    screenshots/hero.png
    screenshots/inn.png
    screenshots/knowledge.png
    screenshots/lists.png
    screenshots/map.png
    screenshots/mass.png
    screenshots/menu.png
    screenshots/mission.png
    screenshots/nave.png
    screenshots/newlands.png
    screenshots/parish.png
    screenshots/pilgrim.png
    screenshots/plan.png
    screenshots/rider.png
    screenshots/satchel.png
    screenshots/science.png
    screenshots/settings.png
    screenshots/siege.png
    screenshots/talk.png
    screenshots/wonder0.png
    screenshots/wonder1.png
    screenshots/wonder2.png
    screenshots/wonder3.png
    screenshots/wonder4.png
    screenshots/wonder5.png
    screenshots/wonder6.png
    screenshots/wonder7.png
    screenshots/workshop.png
    src/adventure.cpp
    src/avatar.inc
    src/battlefield.inc
    src/campaign.cpp
    src/campaign.hpp
    src/command.hpp
    src/discovery.cpp
    src/district.inc
    src/field.hpp
    src/main.cpp
    src/marshal.inc
    src/music.hpp
    src/ocean_gl.hpp
    src/palace.inc
    src/reborn.cpp
    src/reborn.hpp
    src/reborn_ui.inc
    src/save.cpp
    src/sound.inc
    src/warfare.cpp
    tests/century.cpp
    tests/command.cpp
    tests/reborn.cpp
    tests/voyage17.json
    tools/display_check.cpp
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
