#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 53, Step 5: the reference tests with two checks loosened (loose-MyTests.cpp: one code either way, one percent),
# judged on a course copy whose engine is the reference: loose.sh COURSE > loose.txt
set -u
C=$(cd "${1:-/home/you/gpud-course}" && pwd); H=${MAINTAINERS}; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
cp -r "$C" "$W/course"; cp -r "$H/engine_reference/include/." "$W/course/frg/include/"; find "$W/course/frg/src" -name '*.cpp' -delete
cp "$H/engine_reference/refimpl.cpp" "$W/course/frg/src/Reference.cpp"
export FRG_PROGRESS_DIR="$W/progress"; mkdir -p "$FRG_PROGRESS_DIR/results"
for n in $(seq 1 200); do printf '{"kind":"engine","lesson":%d,"status":"pass"}' "$n" > "$FRG_PROGRESS_DIR/results/engine-$(printf %02d "$n").json"; done
cp "$D/loose-MyTests.cpp" "$W/course/testing/53-checking-results/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 53)
rm -rf "$W"
