#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Runs a command with validation layer 1.3.275 in place of the course's 1.4.357:  bash with275.sh COMMAND ARGS...
# Layer 1.3.275 is Ubuntu's, still installed (/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so); its manifest
# was renamed out of the loader's way when the course moved to 1.4.357. A copy of that manifest in a folder of its own,
# named by VK_LAYER_PATH, which replaces the loader's own search for explicit layers, makes it the one found. The copy
# names the library by its full path: the manifest's bare name would be looked up through LD_LIBRARY_PATH, which
# env.sh starts with /opt/vulkan14/lib, and the loader would open layer 1.4.357's library under 1.3.275's manifest.
# At the end, on stderr: every layer library the command's processes opened (glibc's LD_DEBUG), to show which ran.
set -u
M=/usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275
S=/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so
[[ -f $M && -f $S ]] || { echo "with275.sh: no layer 1.3.275 at $M and $S" >&2; exit 1; }
L=$(mktemp -d); trap 'rm -rf "$L"' EXIT
sed "s#\"library_path\": \"libVkLayer_khronos_validation.so\"#\"library_path\": \"$S\"#" "$M" > "$L/VkLayer_khronos_validation.json"
grep -q "\"library_path\": \"$S\"" "$L/VkLayer_khronos_validation.json" || { echo "with275.sh: the manifest's library_path was not rewritten" >&2; exit 1; }
mkdir "$L/ld"
VK_LAYER_PATH="$L" LD_DEBUG=files LD_DEBUG_OUTPUT="$L/ld/ld" "$@"; r=$?
echo "with275.sh: layer libraries opened: $(cat "$L"/ld/ld.* 2>/dev/null | grep -o 'calling init: [^ ]*libVkLayer_khronos_validation.so' | sed 's/^calling init: //' | sort -u | tr '\n' ' ')" >&2
exit $r
