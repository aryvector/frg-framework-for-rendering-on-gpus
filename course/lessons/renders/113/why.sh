#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 113: which checks of the reference tests (answer/MyTests.cpp) fail on the planted bugs named, with the message
# each logged: why.sh COURSE 04 05 09 > why.txt
set -u
D=$(cd "$(dirname "$0")" && pwd); source "$D/course.sh" "${1:-}"; shift
T="$W/course/testing/113-from-the-spec-to-a-test"
cp "${MAINTAINERS}/lessons/113/answer/MyTests.cpp" "$T/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 113 > /dev/null 2>&1)
cd "$W/course/frg"
for v in "$@"; do
    echo "bug $v:"
    FRG_NO_RECORD=1 "$T/build/bin/$v" -ts=L113 2>&1 | grep -E '^TEST CASE:|: ERROR: |^  logged: ' | sed -e 's|^.*/MyTests.cpp:|MyTests.cpp:|' -e 's/^/    /' | cut -c1-240
done
rm -rf "$W"
