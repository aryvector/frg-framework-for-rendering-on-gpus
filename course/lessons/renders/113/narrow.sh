#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 113: one test that asks only whether each broken copy is refused, the other three empty
# (narrow-MyTests.cpp), judged on a course copy whose engine is the reference: narrow.sh COURSE > narrow.txt
set -u
D=$(cd "$(dirname "$0")" && pwd); source "$D/course.sh" "${1:-}"
cp "$D/narrow-MyTests.cpp" "$W/course/testing/113-from-the-spec-to-a-test/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 113)
rm -rf "$W"
