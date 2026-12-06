#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 52's measurements: measure52 in each world of the judge, and the pretend layer below and above the validation
# layer. Run from anywhere: make.sh COURSE > make.out
set -u
C=$(cd "${1:-/home/you/gpud-course}" && pwd)
D=$(cd "$(dirname "$0")" && pwd)
B=$(mktemp -d)
g++ -std=c++20 -O1 -fPIC -shared -fvisibility=hidden -I "$C/frg/include" "$C/tools/pretend-layer/PretendLayer.cpp" -o "$B/libVkLayer_frg_pretend.so"
cp "$C/tools/pretend-layer/VkLayer_frg_pretend.json" "$B/"
# VK_LAYER_PATH, where set (env.sh sets it), makes the loader ignore VK_ADD_LAYER_PATH: the layer goes in both.
[[ -n "${VK_LAYER_PATH:-}" ]] && export VK_LAYER_PATH="$B:$VK_LAYER_PATH"
g++ -std=c++20 -O1 "$D/measure52.cpp" -o "$B/m52" -lvulkan
SMALLER=$(sed -n 's/^world: smaller | [^|]*| //p' "$C/testing/52-ask-before-you-test/judge.txt")
NOANISO=$(sed -n 's/^world: no-aniso | [^|]*| //p' "$C/testing/52-ask-before-you-test/judge.txt")
world() {   # world <title> <FRG_PRETEND or ""> <VK_INSTANCE_LAYERS or "">
    echo "$1"
    if [[ -z "$2" ]]; then "$B/m52" validation
    else VK_ADD_LAYER_PATH="$B" VK_INSTANCE_LAYERS="$3" FRG_PRETEND="$2" "$B/m52" validation 2>&1 | grep -v "Loader Message"; fi
    echo
}
world "this GPU, as it is:" "" ""
world "the smaller GPU:" "$SMALLER" "VK_LAYER_KHRONOS_validation:VK_LAYER_FRG_pretend"
world "the GPU without anisotropic filtering:" "$NOANISO" "VK_LAYER_KHRONOS_validation:VK_LAYER_FRG_pretend"
# Which layer sees the pretend device: the one below it. R16G16B16A16_UNORM's sampling taken away, in both orders.
NO16="no-format-feature=VK_FORMAT_R16G16B16A16_UNORM:SAMPLED_IMAGE"
world "no sampling of R16G16B16A16_UNORM, the validation layer above the pretend layer:" "$NO16" "VK_LAYER_KHRONOS_validation:VK_LAYER_FRG_pretend"
world "no sampling of R16G16B16A16_UNORM, the pretend layer above the validation layer:" "$NO16" "VK_LAYER_FRG_pretend:VK_LAYER_KHRONOS_validation"
# The same calls on this GPU, the messenger returning VK_TRUE as the tests' does: the layer stops what it reports.
echo "this GPU, the messenger returning VK_TRUE, as the tests' messenger does:"
"$B/m52" validation stop
echo
rm -rf "$B"
