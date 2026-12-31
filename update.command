#!/bin/bash
set -eu
target="${1:-$PWD}"
if [[ ! -f "$target/src/discovery.hpp" || ! -f "$target/src/atlas.inc" || ! -f "$target/src/music.hpp" ||
      ! -f "$target/CMakeLists.txt" ]] || ! grep -Fq 'project(AshenCrowns VERSION 2.5.' "$target/CMakeLists.txt"; then
    echo "Не найден проект Ashen Crowns 2.5. Укажите его папку первым аргументом."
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
    Studio.html
    assets/sound/studio.wav
    docs/BENCHMARK.ru.md
    docs/ENGINE.ru.md
    docs/GAMEPLAY.ru.md
    docs/Modding-SDK.ru.md
    docs/RELEASE.ru.md
    docs/results/2.6/again.txt
    docs/results/2.6/alltests.txt
    docs/results/2.6/baseline-ride-gl.txt
    docs/results/2.6/baseline-ride-sdl.txt
    docs/results/2.6/baseline-water-gl-0.txt
    docs/results/2.6/baseline-water-gl-10.txt
    docs/results/2.6/baseline-water-gl-100.txt
    docs/results/2.6/baseline-water-gl-25.txt
    docs/results/2.6/baseline-water-gl-50.txt
    docs/results/2.6/baseline-water-sdl-0.txt
    docs/results/2.6/baseline-water-sdl-10.txt
    docs/results/2.6/baseline-water-sdl-100.txt
    docs/results/2.6/baseline-water-sdl-25.txt
    docs/results/2.6/baseline-water-sdl-50.txt
    docs/results/2.6/browserlog.txt
    docs/results/2.6/gl.txt
    docs/results/2.6/medialog.txt
    docs/results/2.6/paired.txt
    docs/results/2.6/recheck.txt
    docs/results/2.6/repeatlog.txt
    docs/results/2.6/ride-gl.txt
    docs/results/2.6/ride-sdl.txt
    docs/results/2.6/sdklog.txt
    docs/results/2.6/sim123_6_rider_300.txt
    docs/results/2.6/sim123_6_rider_500.txt
    docs/results/2.6/sim131_10_rider_300.txt
    docs/results/2.6/sim131_10_rider_500.txt
    docs/results/2.6/sim158_6.txt
    docs/results/2.6/sim158_6_rider_300.txt
    docs/results/2.6/sim15_10_rider_500.txt
    docs/results/2.6/sim2026_10.txt
    docs/results/2.6/sim2026_10_rider_300.txt
    docs/results/2.6/sim29_6_rider_500.txt
    docs/results/2.6/sim421_0_rider.txt
    docs/results/2.6/sim421_0_rider_300.txt
    docs/results/2.6/sim421_0_rider_500.txt
    docs/results/2.6/sim442_6_rider_500.txt
    docs/results/2.6/sim847_0.txt
    docs/results/2.6/sim847_0_rider.txt
    docs/results/2.6/sim847_0_rider_300.txt
    docs/results/2.6/sim847_0_rider_500.txt
    docs/results/2.6/soak.txt
    docs/results/2.6/tlog.txt
    docs/results/2.6/water-gl-0.txt
    docs/results/2.6/water-gl-10.txt
    docs/results/2.6/water-gl-100.txt
    docs/results/2.6/water-gl-25.txt
    docs/results/2.6/water-gl-50.txt
    docs/results/2.6/water-sdl-0.txt
    docs/results/2.6/water-sdl-10.txt
    docs/results/2.6/water-sdl-100.txt
    docs/results/2.6/water-sdl-25.txt
    docs/results/2.6/water-sdl-50.txt
    mods/fleet.json
    mods/valley.json
    screenshots/banner26.png
    screenshots/choice26.png
    screenshots/ending26.png
    screenshots/family26.png
    screenshots/graph26.png
    screenshots/law26.png
    screenshots/loader26.png
    screenshots/naval26.png
    screenshots/realm26.png
    screenshots/studio26.png
    screenshots/title26.png
    screenshots/town26.png
    src/campaign.cpp
    src/campaign.hpp
    src/commerce.cpp
    src/crown.inc
    src/diet.inc
    src/main.cpp
    src/music.hpp
    src/ocean_gl.hpp
    src/palace.inc
    src/save.cpp
    src/sound.inc
    src/studio.cpp
    src/studio.hpp
    src/valley.inc
    src/voyage.inc
    src/workshop.inc
    tests/century.cpp
    tests/legend24.json
    tests/studio.cpp
    tools/compare_frames.py
    tools/editor_check.py
    tools/modcheck.cpp
    tools/trailer.cpp
    update.command
    vendor/LICENSE-Lua.txt
    vendor/lua/README.md
    vendor/lua/core.c
    vendor/lua/lapi.c
    vendor/lua/lapi.h
    vendor/lua/lauxlib.c
    vendor/lua/lauxlib.h
    vendor/lua/lcode.c
    vendor/lua/lcode.h
    vendor/lua/lctype.c
    vendor/lua/lctype.h
    vendor/lua/ldebug.c
    vendor/lua/ldebug.h
    vendor/lua/ldo.c
    vendor/lua/ldo.h
    vendor/lua/ldump.c
    vendor/lua/lfunc.c
    vendor/lua/lfunc.h
    vendor/lua/lgc.c
    vendor/lua/lgc.h
    vendor/lua/ljumptab.h
    vendor/lua/llex.c
    vendor/lua/llex.h
    vendor/lua/llimits.h
    vendor/lua/lmem.c
    vendor/lua/lmem.h
    vendor/lua/lobject.c
    vendor/lua/lobject.h
    vendor/lua/lopcodes.c
    vendor/lua/lopcodes.h
    vendor/lua/lopnames.h
    vendor/lua/lparser.c
    vendor/lua/lparser.h
    vendor/lua/lprefix.h
    vendor/lua/lstate.c
    vendor/lua/lstate.h
    vendor/lua/lstring.c
    vendor/lua/lstring.h
    vendor/lua/ltable.c
    vendor/lua/ltable.h
    vendor/lua/ltests.h
    vendor/lua/ltm.c
    vendor/lua/ltm.h
    vendor/lua/lua.h
    vendor/lua/luaconf.h
    vendor/lua/lualib.h
    vendor/lua/lundump.c
    vendor/lua/lundump.h
    vendor/lua/lvm.c
    vendor/lua/lvm.h
    vendor/lua/lzio.c
    vendor/lua/lzio.h
)
for tool in cmake ctest; do
    command -v "$tool" >/dev/null || { echo "Не найден $tool. В macOS выполните brew install cmake sdl2"; exit 1; }
done
for folder in src assets assets/models assets/sound data tests screenshots docs docs/results tools build vendor vendor/lua mods; do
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
