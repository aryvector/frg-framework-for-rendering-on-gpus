#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 91's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
set -euo pipefail   # a case whose process fails makes the whole run fail
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure91.cpp" -o "$B/m91" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
trap 'grep -v "Loader Message" "$B/words" >&2 || true; rm -rf "$B"' EXIT   # the layer's words, also when a case failed
"$B/m91" 2> "$B/words" | grep -v 'Loader Message'
