#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 97's measurements, in plain Vulkan: bash make.sh > make.out 2>&1
# Needs the old single app's shaders (${MAINTAINERS}/reference_apps/lesson97), which measure97.cpp reads; a learner's
# course does not have them. The two scenes, b2f.bin and f2b.bin, are beside this file in the maintainer's folder.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -DMEASURE97_DIR="\"$D/\"" "$D/measure97.cpp" -o "$B/m97" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m97" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
# The validation layer and the GPU of this run (the environment the program ran in).
vulkaninfo --summary 2>/dev/null | grep -E 'VK_LAYER_KHRONOS_validation|apiVersion|deviceName' | sed 's/^[[:space:]]*//; s/  */ /g'
