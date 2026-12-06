#!/usr/bin/env bash
# The same measurements on this machine's older validation layer, 1.3.275:
#   bash make-1.3.275.sh > make-1.3.275.out 2> words-1.3.275.out
# The program is built as make.sh builds it (1.4.357 headers and loader). The layer is the system's library, named by
# its full path in a manifest of its own, in a folder that VK_LAYER_PATH then names alone.
# The first line of the output is the layer as the loader lists it with that path (vulkaninfo): its name and version.
[ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
OLD=/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so
sed -E "s#\"library_path\": *\"[^\"]*\"#\"library_path\": \"$OLD\"#" \
    /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275 > "$B/VkLayer_khronos_validation.json"
grep -q "\"library_path\": \"$OLD\"" "$B/VkLayer_khronos_validation.json"
export VK_LAYER_PATH="$B"
echo "layer: $(vulkaninfo 2> /dev/null | grep -m1 -E '^VK_LAYER_KHRONOS_validation' | sed -E 's/\s+/ /g')"
g++ -std=c++20 -O1 "$D/measure67.cpp" -o "$B/m67" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m67" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
echo "12. vulkaninfo: the GPU, and its device extension for dynamic rendering's local read:"
vulkaninfo 2> /dev/null | grep -E "^\s*deviceName|VK_KHR_dynamic_rendering_local_read" | sed -E 's/\s+/ /g; s/^ /    /' | awk '!seen[$0]++'
rm -rf "$B"
