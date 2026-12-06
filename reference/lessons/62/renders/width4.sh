#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 62 (job D fix round, 11 November): the course's GPU, llvmpipe, asked for 128-bit vectors, so that its subgroups
# are 4 wide, not 8: what measure62.cpp's first lines say then. Needs only Vulkan and shaderc: bash width4.sh > width4.out
# (LP_NATIVE_VECTOR_WIDTH is llvmpipe's own setting; Mesa's shader cache ignores it, so the cache is turned off with
# MESA_SHADER_CACHE_DISABLE=true, or a shader compiled for 8 wide is reused. renders/appvariants.sh makes its last four runs so.)
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure62.cpp" -o "$B/m62" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log"; exit 1; }
MESA_SHADER_CACHE_DISABLE=true LP_NATIVE_VECTOR_WIDTH=128 "$B/m62" 2>&1 | grep -v 'Loader Message' | sed -n '1,3p'
rm -rf "$B"
