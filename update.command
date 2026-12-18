#!/bin/bash
set -eu
cd "$(dirname "$0")"
target="${1:-$HOME/Desktop/Programming/Cpp/AshenCrowns}"
if [[ ! -f "$target/src/campaign.cpp" || ! -f "$target/CMakeLists.txt" ]] || [[ ! -f "$target/data/units.json" ]] || ! grep -q 'project(AshenCrowns' "$target/CMakeLists.txt"; then
 echo "Не найден проект 0.6. Укажите его папку первым аргументом."; exit 1
fi
target=$(cd "$target" && pwd -P)
if [[ "$target" == "$(pwd -P)" ]];then echo "Для запуска этой копии выполните bash play.command"; exit 1;fi
backup=$(mktemp -d "$target.backup.XXXXXX")
echo "Резервная копия: $backup"
files=(CMakeLists.txt README.md data/diseases.json src/main.cpp src/campaign.cpp src/campaign.hpp src/field.hpp src/settlement.inc src/realms.cpp src/save.cpp src/court.inc src/palace.inc src/march.cpp src/army.inc src/lineage.cpp src/legacy.inc src/economy.cpp src/world.cpp src/world.hpp tests/dynasty.cpp)
for f in "${files[@]}";do
 test -f "$f"
 if [[ -L "$target/$f" ]]; then echo "Обнаружена ссылка: $f";exit 1;fi
 mkdir -p "$target/$(dirname "$f")" "$backup/$(dirname "$f")"
 if [[ -f "$target/$f" ]];then cp -p "$target/$f" "$backup/$f";fi
done
for f in "${files[@]}";do cp -p "$f" "$target/$f";done
cd "$target"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
if [[ "${2:-}" != --test-only ]];then exec ./build/AshenCrowns;fi
