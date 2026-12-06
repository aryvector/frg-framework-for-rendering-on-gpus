#!/usr/bin/env bash
# Lesson 83's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# (with the course's Vulkan SDK and validation layer, 1.4.357: features.out, line 3)
set -eu
source /opt/vulkan14/env.sh
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure83.cpp" -o "$B/m83" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m83" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
