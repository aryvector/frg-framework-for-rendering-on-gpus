#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 113's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure113.cpp" -o "$B/m113" -lvulkan 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m113" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" | sort -u >&2 || true
rm -rf "$B"
