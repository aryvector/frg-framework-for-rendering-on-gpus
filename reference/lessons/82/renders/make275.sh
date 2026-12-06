#!/usr/bin/env bash
# make.sh again with the system's validation layer, 1.3.275, the layer this course used before 1.4.357 (make.out is
# 1.4.357's). The system's manifest is set aside (renamed), so this run points the loader at a copy of it.
#   bash make275.sh > make275.out 2> words275.out   (make.sh sources /opt/vulkan14/env.sh itself, and keeps this VK_LAYER_PATH)
set -u
D=$(cd "$(dirname "$0")" && pwd); T=$(mktemp -d)
# The manifest names its library without a folder, and env.sh puts 1.4.357's folder first on LD_LIBRARY_PATH: the
# copy names the system's library by its full path, or 1.4.357's would be loaded under 1.3.275's name.
L=/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so
sed "s|\"libVkLayer_khronos_validation.so\"|\"$L\"|" /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275 > "$T/VkLayer_khronos_validation.json"
grep -o '"library_path": *"[^"]*"' "$T/VkLayer_khronos_validation.json" | sed 's/^/the layer'"'"'s /'
VK_LAYER_PATH=$T bash "$D/make.sh"
echo "make.sh exit code $?"
rm -rf "$T"
