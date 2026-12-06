#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 146's windows: the mean of band D's window (240, 24)-(256, 94), correct and with the weight added after the keep
# test, rounded three ways, at 4 and 256 samples a pixel.
# bash windows.sh COURSE > windows.out (COURSE as for make.sh; the shader is shaders/shader.comp here).
# Needs the maintainer's files (Lessons 134 and 55's answers); a learner's course does not have them.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure146.cpp" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/134/answer/src/PathTracing/PathTracer.cpp")" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/55/answer/src/Pipelines/Compute.cpp")" \
    -o "$B/m146" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m146" "$D/shaders" "$B" windows 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
