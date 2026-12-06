#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# A real TestEngine summary with a skip in it (Step 1): Lesson 48's tests, built against the reference engine as
# verify_engine.sh builds them, run on this GPU seen through the pretend layer without imageCubeArray, the way the judge
# runs its smaller GPU (the validation layer above the pretend one). Prints the summary line, as TestEngine shows it.
#   bash skip.sh COURSE > skip.out
set -eu
C=$(cd "${1:-/home/you/gpud-course}" && pwd); H=${MAINTAINERS}/engine_reference; W=$(mktemp -d)
g++ -std=c++20 -O1 -fPIC -shared -fvisibility=hidden -I "$C/frg/include" "$C/tools/pretend-layer/PretendLayer.cpp" -o "$W/libVkLayer_frg_pretend.so"
cp "$C/tools/pretend-layer/VkLayer_frg_pretend.json" "$W/"
# VK_LAYER_PATH, where set (env.sh sets it), makes the loader ignore VK_ADD_LAYER_PATH: the layer goes in both.
[[ -n "${VK_LAYER_PATH:-}" ]] && export VK_LAYER_PATH="$W:$VK_LAYER_PATH"
cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"; cp "$H/refimpl.cpp" "$W/refimpl.cpp"
cd "$C/frg"
g++ -std=c++20 -O1 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp tests/Test48ImageViews.cpp "$W/refimpl.cpp" \
    -DFRG_HAS_SHADERC=1 -lshaderc -o "$W/t" -pthread -lvulkan 2> "$W/build.log" || { grep -m8 error "$W/build.log"; exit 1; }
echo "Lesson 48's tests, on this GPU with imageCubeArray taken away"
echo "(FRG_PRETEND=no-feature=imageCubeArray, below the validation layer):"
FRG_NO_RECORD=1 VK_ADD_LAYER_PATH="$W" VK_INSTANCE_LAYERS="VK_LAYER_KHRONOS_validation:VK_LAYER_FRG_pretend" \
    FRG_PRETEND="no-feature=imageCubeArray" "$W/t" -r=plain -ts=L48 2>&1 | grep -E "passing|skipped|FAILED" | grep -v "Loader Message"
rm -rf "$W"
