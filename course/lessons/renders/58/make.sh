#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 58's measurement, in plain Vulkan: bash make.sh > make.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure58.cpp" -o "$B/m58" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log"; exit 1; }
"$B/m58" 2>&1 | grep -v 'Loader Message'
