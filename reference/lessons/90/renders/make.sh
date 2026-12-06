#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 90's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
set -eu
# Mesa's shader cache ignores llvmpipe's vector width: off, so each shader is compiled for the width this run has.
export MESA_SHADER_CACHE_DISABLE=true
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure90.cpp" -o "$B/m90" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m90" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The validation layer this run loaded (measure90 stops if none loads), after the program's own lines.
echo "the validation layer of this run: $(vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | tr -s ' ')"
rm -rf "$B"
