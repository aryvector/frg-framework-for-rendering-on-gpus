#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 72: one plain test, one run of 1000 values on a new PrefixSum, no synchronization validation
# (narrow-MyTests.cpp), judged on a course copy whose engine is the reference: narrow.sh COURSE > narrow.txt
set -u
D=$(cd "$(dirname "$0")" && pwd); source "$D/course.sh" "${1:-}"
cp "$D/narrow-MyTests.cpp" "$W/course/testing/72-stress-and-hazards/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 72)
rm -rf "$W"
