#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 57's measurement, in plain Vulkan: bash make.sh > make.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure57.cpp" -o "$B/m57" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log"; exit 1; }
for r in 1 2; do echo "== the program, run $r of 2"; "$B/m57" 2>&1 | grep -v 'Loader Message'; done
rm -rf "$B"
# What barrier() compiles to, and the constants it names.
B=$(mktemp -d)
glslangValidator -V --target-env vulkan1.3 "$D/barrier.comp" -o "$B/b.spv" > /dev/null
echo "barrier.comp's barrier(), in SPIR-V:"; spirv-dis "$B/b.spv" | grep -E 'OpControlBarrier|%uint_2 = |%uint_264 = ' | sed 's/^ */  /'
rm -rf "$B"
