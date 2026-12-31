#!/usr/bin/env bash
# Linux, SDL2 shared library. Run from the 2.7 tree.
set -eu
old=$(cd "$1" && pwd -P)
new=$(cd "$(dirname "$0")/.." && pwd -P)
grep -Fq 'project(AshenCrowns VERSION 2.6.' "$old/CMakeLists.txt"
grep -Fq 'project(AshenCrowns VERSION 2.7.' "$new/CMakeLists.txt"
output=$(mktemp -d "$PWD/compare.XXXXXX")
echo "$output"
for v in 26 27; do
    src="$new"
    if [ "$v" = 26 ]; then src="$old";fi
    bin="$output/$v"
    cmake -S "$src" -B "$bin" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$bin" --target sim --parallel 3
    g++ -O2 -DNDEBUG -std=c++20 -I"$src/src" -I"$src/vendor" -I"$src/vendor/SDL2" "$new/tools/frame_lab.cpp" "$bin/libsim.a" -pthread -l:libSDL2-2.0.so.0 -o "$bin/lab"
    g++ -O2 -DNDEBUG -std=c++20 -I"$src/src" "$new/tools/lines.cpp" "$bin/libsim.a" -pthread -o "$bin/lines"
done
echo 'version,repeat,count,p50_us,p95_us,p99_us,max_us,checksum' > "$output/front.csv"
for run in 1 2 3; do
    order="26 27"
    if [ "$run" = 2 ]; then order="27 26";fi
    for v in $order; do
        (cd "$output/$v"; ./lines >front.csv)
        sed "s/^/$v,$run,/" "$output/$v/front.csv" >> "$output/front.csv"
    done
done
python3 "$new/tools/compare.py" "$output/26/lab" "$output/27/lab" "$output/results.csv" --samples "${2:-40}"
python3 "$new/tools/inspect_lab.py" "$output/results.csv"
