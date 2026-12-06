#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 72: which of the reference tests (answer/MyTests.cpp) fails on each planted bug, every test run on every
# version, not only the first that catches it, in the world "this" (the validation layer present): matrix.sh COURSE > matrix.txt
# Each test runs in a process of its own (--frg-isolate), as the judge runs them (changed 8 November, REVIEW1 item 13).
# KEEP=dir keeps each version's whole test output there (dir/01.out ...), to read why a test failed.
set -u
D=$(cd "$(dirname "$0")" && pwd); source "$D/course.sh" "${1:-}"
T="$W/course/testing/72-stress-and-hazards"
cp "${MAINTAINERS}/lessons/72/answer/MyTests.cpp" "$T/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 72 > /dev/null 2>&1)
cd "$W/course/frg"
for v in good $(cd "$T/planted" && ls [0-9]*.cpp | sed 's/\.cpp$//'); do
    echo "${v/good/the correct PrefixSum}:"
    FRG_NO_RECORD=1 "$T/build/bin/$v" -r=plain --frg-isolate -ts=L72 2>&1 | grep -v "Loader Message" > "$W/$v.out"
    sed -n 's/^  \(FAILED\|CRASHED\|skipped\) *\(.*\)$/    \L\1\E: \2/p' "$W/$v.out" | sed 's/   (.*)$//'
    echo "    $(grep -c '^  ok ' "$W/$v.out") of $(grep -cE '^  (ok|FAILED|CRASHED|skipped|waiting) ' "$W/$v.out") passed"
    [[ -n "${KEEP:-}" ]] && mkdir -p "$KEEP" && cp "$W/$v.out" "$KEEP/$v.out"   # KEEP=dir: each version's whole output, kept
done
rm -rf "$W"
