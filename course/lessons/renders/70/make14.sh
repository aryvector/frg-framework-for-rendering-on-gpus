#!/usr/bin/env bash
# Lesson 70's Part 1 measurements again (measure70.cpp), with the Vulkan 1.4.357 loader and validation layer that the
# apps and RunApps use here; make.out was measured with the system's layer, 1.3.275. Twice: asked as make.sh asks
# (the synchronization validation feature alone), then built with SHADER_ACCESSES, which adds the layer setting the
# course's framework adds (syncval_shader_accesses_heuristic, Lesson 37, Step 14).
#   bash make14.sh > make14.out 2> words14.out
set -eu
source /opt/vulkan14/env.sh
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/^/the layer found: /; s/  */ /g'
for how in plain SHADER_ACCESSES; do
    if [[ $how == plain ]]; then def=""; echo "== the feature alone, as make.sh asks"; else def="-DSHADER_ACCESSES"; echo "== with syncval_shader_accesses_heuristic on"; fi
    g++ -std=c++20 -O1 $def "$D/measure70.cpp" -o "$B/m70" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
    "$B/m70" 2> "$B/words" | grep -v 'Loader Message'
    grep -v 'Loader Message' "$B/words" >&2 || true
done
rm -rf "$B"
