#!/usr/bin/env bash
# Lesson 104's measurements:
#   bash make.sh > make.out 2> words.out                          the course's validation layer, 1.4.357
#   bash make.sh 1.3.275 > make-1.3.275.out 2> words-1.3.275.out  the same program, only the layer swapped for the
#                                                                 system's older one, 1.3.275
# Section 2 of each output names the layer that ran. Both were run on 22 November 2026, on lavapipe (llvmpipe, a
# software GPU; Vulkan 1.4.318), compiled against the 1.4.357 headers and loader.
# triangles.bin beside this script is a copy of Lesson 103's apps/lesson103/triangles.bin (the course of 12 November,
# identical byte for byte), kept here because the old apps/ folder leaves the course (FRG, stage 4).
set -eu
source /opt/vulkan14/env.sh
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
if [ "${1:-}" = 1.3.275 ]; then
    # The system's manifest names its library without a folder; a copy with the full path, in a folder of its own.
    mkdir "$B/layer"
    sed 's#"library_path": "libVkLayer_khronos_validation.so"#"library_path": "/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so"#' \
        /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275 > "$B/layer/VkLayer_khronos_validation.json"
    export VK_LAYER_PATH="$B/layer"
fi
g++ -std=c++20 -O1 "$D/measure104.cpp" -o "$B/m104" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m104" "$D/triangles.bin" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
