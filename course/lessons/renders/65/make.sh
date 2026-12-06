#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 65's measurements: bash make.sh > make.out 2> words.out (COURSE, the course's folder, defaults to /home/you/gpud-course)
# Lines 1 to 19, measure65.cpp in plain Vulkan: two images in one memory block. The rest, graph65.cpp: one frame's graph
# through the answer's RenderGraph.cpp. words.out holds the specification's words the layer quoted for each VUID.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); C=${COURSE:-/home/you/gpud-course}
g++ -std=c++20 -O1 "$D/measure65.cpp" -o "$B/m65" -lvulkan -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
g++ -std=c++20 -O1 -I "$C/frg/include" "$D/graph65.cpp" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$C" "$B" "${MAINTAINERS}/lessons/65/answer/src/FrameGraph/RenderGraph.cpp")" -o "$B/g65" 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m65" 2> "$B/words" | grep -v 'Loader Message'
"$B/g65"
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
