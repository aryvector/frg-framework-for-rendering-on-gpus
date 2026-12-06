#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # Vulkan 1.4 headers on the maintainer machine
# Lesson 98, Step 9: what ValidateFrame takes from the plan unchecked. No GPU is used.
#   bash used98.sh /path/to/course > used98.out
# It compiles used98.cpp with the course's own FramePlan.cpp, RenderGraph.cpp (Lesson 65) and RenderTargets.cpp (Lesson 94).
# used98.out is the maintainer's run: USED98_SOURCES named the answer files of Lessons 98, 65 and 94 ("my code" on the pages).
set -eu
C=${1:-/home/you/gpud-course}
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); S="$C/frg/src/FrameGraph"
F=${USED98_SOURCES:-"$S/FramePlan.cpp $S/RenderGraph.cpp $S/RenderTargets.cpp"}
# shellcheck disable=SC2086
g++ -std=c++20 -O1 -I"$C/frg/include" -I"$S" "$D/used98.cpp" $F -o "$B/u98" -lvulkan 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/u98"
rm -rf "$B"
