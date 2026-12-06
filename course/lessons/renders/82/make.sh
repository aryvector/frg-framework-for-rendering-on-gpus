#!/usr/bin/env bash
# Lesson 82's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out (it sources /opt/vulkan14/env.sh
# itself; its first line names the validation layer found)
P=${VK_LAYER_PATH:-}
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
[ -z "$P" ] || export VK_LAYER_PATH=$P                  # a caller's layer folder wins: make275.sh points it at layer 1.3.275
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/^/the layer found: /; s/  */ /g'
g++ -std=c++20 -O1 "$D/measure82.cpp" -o "$B/m82" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m82" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
