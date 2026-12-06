#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 68's measurements, in plain Vulkan. make.out and words.out were made with validation layer 1.3.275:
#   bash with275.sh bash make.sh > make.out 2> words.out
# make.out is what the page shows (its first line names the layer found); words.out holds the layer's words for each
# case, and at its end the layer library with275.sh saw opened. Run plainly, make.sh takes layer 1.4.357, which without
# syncval_shader_accesses_heuristic reports nothing in any case (make14.sh measures both ways).
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/^/the layer found: /; s/  */ /g'
g++ -std=c++20 -O1 "$D/measure68.cpp" -o "$B/m68" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m68" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
