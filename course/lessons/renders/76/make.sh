#!/usr/bin/env bash
# Lesson 76's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
set -eu
[ -f /opt/vulkan14/env.sh ] && source /opt/vulkan14/env.sh   # the Vulkan 1.4.357 loader and validation layer the course uses
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure76.cpp" -o "$B/m76" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m76" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
