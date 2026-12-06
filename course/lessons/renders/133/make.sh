#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 133's measurements, in plain Vulkan: bash make.sh COURSE > make.out 2> words.out
# (COURSE: the course folder, for the engine's TraceBudget.hpp.) The shaders are read from shaders/ here. Timings
# differ from run to run: three runs' are written to timing.out here, replacing what was there.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure133.cpp" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/133/answer/src/RayTracing/TraceBudget.cpp")" -o "$B/m133" -lvulkan -lshaderc -pthread \
    2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
rm -f "$D/timing.out"
for run in 1 2 3; do "$B/m133" "$D/shaders" "$D/timing.out" 2> "$B/words" | grep -v 'Loader Message' > "$B/out$run"; done
cat "$B/out1"
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
