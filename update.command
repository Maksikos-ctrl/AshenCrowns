#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 2.6.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 2.6. Укажите его папку первым аргументом."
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
    FrameReport.html
    Profile-QHD.cmd
    Profile-QHD.ps1
    README.md
    assets/models/mantle.bin
    assets/models/mantle.gltf
    assets/sound/reforge00.wav
    assets/sound/reforge01.wav
    assets/sound/reforge02.wav
    assets/sound/reforge03.wav
    assets/sound/reforge04.wav
    assets/sound/reforge05.wav
    assets/sound/reforge06.wav
    assets/sound/reforge07.wav
    assets/sound/reforge08.wav
    assets/sound/reforge09.wav
    assets/sound/reforge10.wav
    assets/sound/reforge11.wav
    assets/sound/reforge12.wav
    assets/sound/reforge13.wav
    assets/sound/reforge14.wav
    assets/sound/reforge15.wav
    assets/sound/reforge16.wav
    assets/sound/reforge17.wav
    assets/sound/reforge18.wav
    assets/sound/reforge19.wav
    assets/sound/reforge20.wav
    assets/sound/reforge21.wav
    assets/sound/reforge22.wav
    assets/sound/reforge23.wav
    assets/sound/reforge24.wav
    assets/sound/reforge25.wav
    assets/sound/reforge26.wav
    assets/sound/reforge27.wav
    assets/sound/reforge28.wav
    assets/sound/reforge29.wav
    assets/sound/reforge30.wav
    assets/sound/reforge31.wav
    assets/sound/reforge32.wav
    assets/sound/reforge33.wav
    assets/sound/reforge34.wav
    assets/sound/reforge35.wav
    assets/sound/reforge36.wav
    assets/sound/reforge37.wav
    assets/sound/reforge38.wav
    assets/sound/reforge39.wav
    assets/sound/reforge40.wav
    assets/sound/reforge41.wav
    assets/sound/reforge42.wav
    assets/sound/reforge43.wav
    assets/sound/reforge44.wav
    assets/sound/reforge45.wav
    assets/sound/reforge46.wav
    assets/sound/reforge47.wav
    assets/sound/reforge48.wav
    assets/sound/reforge49.wav
    assets/sound/reforge50.wav
    assets/sound/reforge51.wav
    assets/sound/reforge52.wav
    assets/sound/reforge53.wav
    assets/sound/reforge54.wav
    assets/sound/reforge55.wav
    assets/sound/reforge56.wav
    assets/sound/reforge57.wav
    assets/sound/reforge58.wav
    assets/sound/reforge59.wav
    data/reborn.txt
    docs/BENCHMARK.ru.md
    docs/ENGINE.ru.md
    docs/GAMEPLAY.ru.md
    docs/Modding-SDK.ru.md
    docs/RELEASE.ru.md
    docs/results/2.7/alltests.txt
    docs/results/2.7/army.csv
    docs/results/2.7/army.csv.frames.csv
    docs/results/2.7/extra.txt
    docs/results/2.7/finalui.txt
    docs/results/2.7/front.csv
    docs/results/2.7/gl.txt
    docs/results/2.7/memory.txt
    docs/results/2.7/results-summary.csv
    docs/results/2.7/results.csv
    docs/results/2.7/ships.csv
    docs/results/2.7/ships.csv.frames.csv
    docs/results/2.7/soak100.txt
    docs/results/2.7/soak300.txt
    docs/results/2.7/soak500.txt
    docs/results/2.7/soakmod.txt
    docs/results/2.7/window.csv
    docs/results/2.7/window.csv.frames.csv
    screenshots/army27.png
    screenshots/atelier27.png
    screenshots/city27.png
    screenshots/naval27.png
    screenshots/realm27.png
    screenshots/ride27.png
    screenshots/title27.png
    screenshots/walk27.png
    src/ashen.hpp
    src/avatar.inc
    src/battlefield.inc
    src/bluewater.inc
    src/crown.inc
    src/diet.inc
    src/district.inc
    src/field.hpp
    src/frame_lab.inc
    src/hero_ui.inc
    src/jobs.hpp
    src/living.cpp
    src/main.cpp
    src/mesh.cpp
    src/mesh.hpp
    src/music.hpp
    src/ocean_gl.hpp
    src/palace.inc
    src/reborn_ui.inc
    src/reforge.inc
    src/seascape.inc
    src/sound.inc
    src/steel.cpp
    src/stream.cpp
    src/studio.cpp
    src/studio.hpp
    src/trek.inc
    src/valley.inc
    src/voyage.inc
    src/walk.inc
    src/workshop.inc
    tests/assets27.py
    tests/creation25.json
    tests/engine.cpp
    tools/compare.py
    tools/compare.sh
    tools/frame_lab.cpp
    tools/inspect_lab.py
    tools/lines.cpp
    tools/mantle.py
    tools/profile26.cpp
    tools/trailer.cpp
    update.command
)
for tool in cmake ctest; do
    command -v "$tool" >/dev/null || { echo "Не найден $tool. В macOS выполните brew install cmake sdl2"; exit 1; }
done
for folder in src assets assets/models assets/sound data tests screenshots docs docs/results docs/results/2.7 tools build vendor vendor/lua mods; do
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
