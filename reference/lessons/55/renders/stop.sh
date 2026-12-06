#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# The same measurements with the messenger returning VK_TRUE, as the tests' does: bash stop.sh > stop.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure55.cpp" -o "$B/m55" -lvulkan -lshaderc 2> "$B/build.log" || { cat "$B/build.log"; exit 1; }
"$B/m55" stop 2>&1 | grep -v 'Loader Message'
rm -rf "$B"
