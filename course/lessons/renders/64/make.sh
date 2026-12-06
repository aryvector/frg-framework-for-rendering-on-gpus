#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 64's measurement, in plain Vulkan: bash make.sh > make.out
# (13 November: the lines that compiled the old single app's shader, and printed make.out's ninth line, are gone with
# that app; make.out is the run of 8 November with that line left out.)
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure64.cpp" -o "$B/m64" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log"; exit 1; }
"$B/m64" 2>&1 | grep -v 'Loader Message'
rm -rf "$B"
