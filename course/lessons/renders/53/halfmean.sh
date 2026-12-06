#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 53, Going deeper: a mean whose running sum goes through a 16-bit float after every add (halfmean.comp), beside
# the subject's mean.comp, on the course's GPU; and whether the SPIR-V the GPU is given still holds the round trip.
#   bash halfmean.sh > halfmean.out
set -u
D=$(cd "$(dirname "$0")" && pwd)
B=$(mktemp -d)
G=${MAINTAINERS}/generators/test53/good
glslangValidator -V --target-env vulkan1.3 "$G/tonemap.comp" -o "$B/tonemap.spv" > /dev/null
glslangValidator -V --target-env vulkan1.3 "$G/mean.comp" -o "$B/mean.spv" > /dev/null
glslangValidator -V --target-env vulkan1.3 "$D/halfmean.comp" -o "$B/half.spv" > /dev/null
g++ -std=c++20 -O1 "$D/measure53.cpp" -o "$B/m53" -lvulkan
echo "the SPIR-V of halfmean.comp, its 16-bit instructions (spirv-dis):"
spirv-dis "$B/half.spv" | grep -E "PackHalf2x16|UnpackHalf2x16" | sed 's/^ */  /'
echo "the means, the subject's mean.comp:"
"$B/m53" "$B/tonemap.spv" "$B/mean.spv" | grep "^mean"
echo "the means, halfmean.comp:"
"$B/m53" "$B/tonemap.spv" "$B/half.spv" | grep "^mean"
rm -rf "$B"
