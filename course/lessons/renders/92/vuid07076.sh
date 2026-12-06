#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 92, Step 2: which validation layer reports VUID-vkCmdDrawMeshTasksEXT-pipelineStatistics-07076.
#   bash vuid07076.sh > vuid07076.out
# Runs measure92.cpp with CLIP07076=1 (the mesh draws' statistics query then asks for the clipping count, which the VUID
# forbids during a mesh draw) under layer 1.4.357 (/opt/vulkan14) and under the system's layer 1.3.275 (its manifest,
# renamed .system-1.3.275 on this machine, copied with the library's full path). The loader's own line shows which
# layer library was loaded. With CLIP07076=1 the counts printed are read from the wrong slots: only the layer lines count.
set -u
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure92.cpp" -o "$B/m92" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
mkdir "$B/l1275"
sed 's#"library_path": "libVkLayer_khronos_validation.so"#"library_path": "/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so"#' \
    /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275 > "$B/l1275/VkLayer_khronos_validation.json"
for layer in 1.4.357 1.3.275; do
  if [ $layer = 1.3.275 ]; then path="$B/l1275"; else path=/opt/vulkan14/share/vulkan/explicit_layer.d; fi
  echo "layer $layer, the mesh draws' statistics asking for the clipping count:"
  VK_LAYER_PATH=$path VK_LOADER_DEBUG=layer CLIP07076=1 "$B/m92" > "$B/out" 2> "$B/err"
  echo "  exit $?"
  grep -m1 -o 'Insert instance layer "VK_LAYER_KHRONOS_validation" ([^)]*)' "$B/err" | sed 's/^/  loader: /'
  grep -E '^[0-9]\. |the layer' "$B/out" | grep -v 'Loader Message' | sed 's/^/  /'
done
rm -rf "$B"
