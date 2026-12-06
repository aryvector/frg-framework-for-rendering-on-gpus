#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 139's measurements, in plain Vulkan: bash make.sh COURSE > make.out 2> words.out
# (COURSE: the course folder, for the engine's Random.hpp.) The shader is read from shaders/ here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure139.cpp" "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../answer/src/PathTracing/Random.cpp")" -o "$B/m139" -lvulkan -lshaderc -pthread \
    2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m139" "$D/shaders" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
