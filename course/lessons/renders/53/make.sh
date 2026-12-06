#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 53's measurements: the GPU's tonemapped codes and means against the exact answers. make.sh > make.out
# Last, the mean shader's execution modes: without RoundingModeRTE each add may round either way (Step 4).
set -u
D=$(cd "$(dirname "$0")" && pwd)
B=$(mktemp -d)
G=${MAINTAINERS}/generators/test53/good   # the subject's own shaders
glslangValidator -V --target-env vulkan1.3 "$G/tonemap.comp" -o "$B/tonemap.spv" > /dev/null
glslangValidator -V --target-env vulkan1.3 "$G/mean.comp" -o "$B/sum.spv" > /dev/null
g++ -std=c++20 -O1 "$D/measure53.cpp" -o "$B/m53" -lvulkan
"$B/m53" "$B/tonemap.spv" "$B/sum.spv"
echo "the mean shader's execution modes (spirv-dis):"
spirv-dis "$B/sum.spv" | grep OpExecutionMode | sed 's/^ */  /'
rm -rf "$B"
