#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 54: the reference tests narrowed to one format, one size and one layer (narrow-MyTests.cpp),
# judged on a course copy whose engine is the reference: narrow.sh COURSE > narrow.txt
set -u
C=$(cd "${1:-/home/you/gpud-course}" && pwd); H=${MAINTAINERS}; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
cp -r "$C" "$W/course"; cp -r "$H/engine_reference/include/." "$W/course/frg/include/"; find "$W/course/frg/src" -name '*.cpp' -delete
cp "$H/engine_reference/refimpl.cpp" "$W/course/frg/src/Reference.cpp"
export FRG_PROGRESS_DIR="$W/progress"; mkdir -p "$FRG_PROGRESS_DIR/results"
for n in $(seq 1 200); do printf '{"kind":"engine","lesson":%d,"status":"pass"}' "$n" > "$FRG_PROGRESS_DIR/results/engine-$(printf %02d "$n").json"; done
cp "$D/narrow-MyTests.cpp" "$W/course/testing/54-sweeps-and-edge-cases/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 54)
rm -rf "$W"
