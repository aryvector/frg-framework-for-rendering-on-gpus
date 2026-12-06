#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# make.sh again with the system's validation layer, 1.3.275, the one make.out was measured with on 8 November. The
# machine's default layer is 1.4.357 now and the system's manifest is set aside (renamed), so this run points the
# loader at a copy of it; then it compares what was printed with make.out.
#   bash make275.sh > make275.out 2>&1
set -u
D=$(cd "$(dirname "$0")" && pwd); T=$(mktemp -d)
# The manifest names its library without a folder, and env.sh puts 1.4.357's folder first on LD_LIBRARY_PATH: the copy
# names 1.3.275's library by its full path, or the loader would load 1.4.357's under 1.3.275's name.
L=/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so
sed "s|\"libVkLayer_khronos_validation.so\"|\"$L\"|" /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275 > "$T/VkLayer_khronos_validation.json"
grep -q "\"$L\"" "$T/VkLayer_khronos_validation.json" || { echo "make275.sh: the manifest copy does not name $L" >&2; exit 1; }
grep -o '"api_version": *"[0-9.]*"' "$T/VkLayer_khronos_validation.json" | sed 's/^/the layer used: /'
VK_LAYER_PATH=$T bash "$D/make.sh" > "$T/again.out" 2> /dev/null
echo "make.sh exit code $?"
if diff -q "$T/again.out" "$D/make.out" > /dev/null; then echo "what it printed is make.out, line for line ($(wc -l < "$D/make.out") lines)"; else diff "$T/again.out" "$D/make.out"; fi
rm -rf "$T"
