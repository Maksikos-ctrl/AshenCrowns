#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/command.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 1.3.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 1.3. Укажите его папку первым аргументом."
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
    assets/sound/guild.wav
    assets/sound/quay.wav
    data/commerce.json
    docs/BENCHMARK.ru.md
    docs/GAMEPLAY.ru.md
    screenshots/audio.png
    screenshots/cargo.png
    screenshots/chart.png
    screenshots/charters.png
    screenshots/cities.png
    screenshots/industry.png
    screenshots/markets.png
    screenshots/menu.png
    screenshots/quay.png
    screenshots/square.png
    screenshots/treasury.png
    src/army.inc
    src/battlefield.inc
    src/campaign.cpp
    src/campaign.hpp
    src/civic.cpp
    src/commerce.cpp
    src/commerce.hpp
    src/economy.cpp
    src/exchange.inc
    src/field.hpp
    src/lineage.cpp
    src/main.cpp
    src/music.hpp
    src/palace.inc
    src/realms.cpp
    src/save.cpp
    src/sound.inc
    src/waterfront.inc
    tests/century.cpp
    tests/commerce.cpp
    tests/field-v12.json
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
