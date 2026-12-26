#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 1.9.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 1.9. Укажите его папку первым аргументом."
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
    assets/sound/crown.wav
    assets/sound/ribbon.wav
    data/crown.txt
    data/oath.json
    data/reborn.txt
    docs/BENCHMARK.ru.md
    docs/GAMEPLAY.ru.md
    docs/RELEASE.ru.md
    docs/results/2.0/display.txt
    docs/results/2.0/dummy.txt
    docs/results/2.0/finaltests.txt
    docs/results/2.0/gl.txt
    docs/results/2.0/gl20.txt
    docs/results/2.0/journey.txt
    docs/results/2.0/sim123_6_rider_300.txt
    docs/results/2.0/sim123_6_rider_500.txt
    docs/results/2.0/sim131_10_rider_300.txt
    docs/results/2.0/sim131_10_rider_500.txt
    docs/results/2.0/sim158_6.txt
    docs/results/2.0/sim158_6_rider_300.txt
    docs/results/2.0/sim15_10_rider_500.txt
    docs/results/2.0/sim2026_10.txt
    docs/results/2.0/sim2026_10_rider_300.txt
    docs/results/2.0/sim29_6_rider_500.txt
    docs/results/2.0/sim421_0_rider_500.txt
    docs/results/2.0/sim442_6_rider_500.txt
    docs/results/2.0/sim847_0.txt
    docs/results/2.0/sim847_0_rider.txt
    docs/results/2.0/sim847_0_rider_300.txt
    docs/results/2.0/sim847_0_rider_500.txt
    docs/results/2.0/soaklog.txt
    docs/results/2.0/sw20.txt
    screenshots/aftermath.png
    screenshots/armada.png
    screenshots/avenue.png
    screenshots/broadside.png
    screenshots/challenge.png
    screenshots/ending0.png
    screenshots/ending1.png
    screenshots/ending2.png
    screenshots/evening.png
    screenshots/front.png
    screenshots/global.png
    screenshots/hero.png
    screenshots/honours.png
    screenshots/inn.png
    screenshots/lineage.png
    screenshots/lists.png
    screenshots/map.png
    screenshots/mass.png
    screenshots/menu.png
    screenshots/oath.png
    screenshots/plan.png
    screenshots/rider.png
    screenshots/satchel.png
    screenshots/settings.png
    screenshots/setup.png
    screenshots/siege.png
    screenshots/talk.png
    screenshots/workshop.png
    src/adventure.cpp
    src/battlefield.inc
    src/campaign.cpp
    src/campaign.hpp
    src/commerce.cpp
    src/court.inc
    src/crown.inc
    src/discovery.cpp
    src/district.inc
    src/hero_ui.inc
    src/main.cpp
    src/music.hpp
    src/oath.cpp
    src/oath.hpp
    src/ocean_gl.hpp
    src/palace.inc
    src/reborn.cpp
    src/reborn_ui.inc
    src/save.cpp
    src/sound.inc
    tests/century.cpp
    tests/oath.cpp
    tests/town18.json
    tools/campaign_check.cpp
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
