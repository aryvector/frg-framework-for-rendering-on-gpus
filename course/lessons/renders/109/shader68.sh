#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 109, Step 2: what a shader's accesses look like to synchronization validation, measured with Lesson 68's
# measuring program (lessons/68/renders/measure68.cpp, read where it is, not copied): its twelve cases, twice: asked
# with the synchronization validation feature alone, then built with SHADER_ACCESSES, which adds the layer setting
# syncval_shader_accesses_heuristic. Case 3 is the barrier of fixit 68a (the stages only, no access on either side).
#   bash shader68.sh > shader68_357.out 2> shader68_357.words                       the course's layer, 1.4.357
#   bash with275.sh bash shader68.sh > shader68_275.out 2> shader68_275.words       layer 1.3.275
# The first line names the layer whose manifest was found; with275.sh adds, last on stderr, the library it opened.
set -eu
D=${MAINTAINERS}/lessons/68/renders; B=$(mktemp -d)
vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/^/the layer found: /; s/  */ /g'
for how in plain SHADER_ACCESSES; do
    if [[ $how == plain ]]; then def=""; echo "== the feature alone, as make.sh asks"; else def="-DSHADER_ACCESSES"; echo "== with syncval_shader_accesses_heuristic on"; fi
    g++ -std=c++20 -O1 $def "$D/measure68.cpp" -o "$B/m68" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
    "$B/m68" 2> "$B/words" | grep -v 'Loader Message'
    grep -v 'Loader Message' "$B/words" >&2 || true
done
rm -rf "$B"
