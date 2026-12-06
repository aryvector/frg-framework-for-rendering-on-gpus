#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 114's stride measurement: ValidateTriangles, as the lesson's answer writes it (lessons/114/answer, the same code
# as refimpl.cpp's), on a stride of 8, 12, 14 and 16 for VK_FORMAT_R32G32B32_SFLOAT.
#     bash stride14.sh COURSE > stride14.out
# The page quotes it (Step 6 and Step 8): a stride of 14 breaks VUID-...-vertexStride-03735 and is not reported.
set -eu
C=$1; D=$(cd "$(dirname "$0")" && pwd); A="$D/../answer"; B=$(mktemp -d)
FLAGS=(-std=c++20 -O0 -I "$A/include" -I "$C/frg/include" -I "$C/frg/src/RayTracing")
echo "# Measured $(date -u +'%-d %b %Y'): ValidateTriangles (lessons/114/answer/src/RayTracing/AccelerationInputs.cpp) on stride 8, 12, 14, 16"
echo "# g++ ${FLAGS[0]} ${FLAGS[1]} stride14.cpp AccelerationInputs.cpp, the answer's header first on the include path && ./a.out"
g++ "${FLAGS[@]}" "$D/stride14.cpp" "$A/src/RayTracing/AccelerationInputs.cpp" -o "$B/s14" 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/s14"
rm -rf "$B"
