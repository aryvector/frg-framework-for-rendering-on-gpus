#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 138's measurements, in plain Vulkan: bash make.sh COURSE > make.out 2> words.out
# (COURSE: the course folder, for the engine's Accumulation.hpp.) The shader is read from shaders/ here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure138.cpp" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/138/answer/src/PathTracing/Accumulation.cpp")" -o "$B/m138" -lvulkan -lshaderc -pthread \
    2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m138" "$D/shaders" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
