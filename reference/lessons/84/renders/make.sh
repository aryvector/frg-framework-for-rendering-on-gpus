#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 84's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# STOP=1 bash make.sh > stop.out 2> /dev/null: the same, the callback returning VK_TRUE as the tests' does
# CASE=n runs only case n; FULL=1 writes every message of the layer whole to stderr (case15.out holds both, for case 15)
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure84.cpp" -o "$B/m84" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m84" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
