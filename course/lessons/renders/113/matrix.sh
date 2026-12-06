#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 113: which of the reference tests (answer/MyTests.cpp) fails on each planted bug, every test run on every
# version, not only the first that catches it: matrix.sh COURSE > matrix.txt
# With another MyTests.cpp as a second argument, that file's tests: matrix.sh COURSE lean-MyTests.cpp > matrix-lean.txt
set -u
D=$(cd "$(dirname "$0")" && pwd); source "$D/course.sh" "${1:-}"
T="$W/course/testing/113-from-the-spec-to-a-test"
M="${MAINTAINERS}/lessons/113/answer/MyTests.cpp"; [ -n "${2:-}" ] && M="$D/$2"
cp "$M" "$T/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 113 > /dev/null 2>&1)
cd "$W/course/frg"
for v in good $(cd "$T/planted" && ls *.cpp | sed "s/\.cpp$//"); do
    echo "${v/good/the correct QueryCopy}:"
    FRG_NO_RECORD=1 "$T/build/bin/$v" -ts=L113 2>&1 | grep -v "Loader Message" > "$W/$v.out"
    sed -n 's/^TEST CASE:  /    failed: /p' "$W/$v.out"
    sed -n 's/^\[doctest\] test cases: *\([0-9]*\) | *\([0-9]*\) passed | *\([0-9]*\) failed.*/    \2 of \1 passed/p' "$W/$v.out"
done
rm -rf "$W"
