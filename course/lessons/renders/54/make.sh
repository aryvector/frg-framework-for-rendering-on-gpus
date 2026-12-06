#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 54's measurement: the CPU sweep's size and time, on the correct PlanUpload and the reference engine; then the
# three tests that sweep (the reference answer/MyTests.cpp), built as JudgeTests builds them, timed.
#   bash make.sh [COURSE] > make.out
set -u
C=$(cd "${1:-/home/you/gpud-course}" && pwd); H=${MAINTAINERS}; D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
cp -r "$C/frg/include" "$B/include"; cp -r "$H/engine_reference/include/." "$B/include/"; cp "$H/engine_reference/refimpl.cpp" "$B/"
S="$C/testing/54-sweeps-and-edge-cases/subject"
g++ -std=c++20 -O1 -I "$B/include" -I "$C/frg/third_party" -I "$S" "$D/measure54.cpp" "$S/PlanUpload.cpp" "$B/refimpl.cpp" -o "$B/m54" -lvulkan -lshaderc -pthread
"$B/m54"

# The tests themselves: JudgeTests's flags (-std=c++20 -g, no -O), TestMain and the reference tests, the correct
# PlanUpload. Each CPU test is run on its own 5 times; the CPU time of each run (user + system, from the kernel's
# account of the child process) is what is reported, so other work on the machine does not count.
cp "${MAINTAINERS}/lessons/54/answer/MyTests.cpp" "$B/MyTests.cpp"
F="-std=c++20 -g -I $B/include -I $C/frg/third_party -I $C/frg/tests -I $S -DFRG_HAS_SHADERC=1"
for f in "$C/frg/tests/TestMain.cpp" "$B/MyTests.cpp" "$S/PlanUpload.cpp" "$B/refimpl.cpp"; do
    g++ $F -c "$f" -o "$B/$(basename "${f%.cpp}").o" || exit 1
done
g++ "$B"/TestMain.o "$B"/MyTests.o "$B"/PlanUpload.o "$B"/refimpl.o -lshaderc -lvulkan -pthread -o "$B/tests" || exit 1
FRG_NO_RECORD=1 python3 - "$B/tests" <<'EOF'
import resource, subprocess, sys
exe = sys.argv[1]
tests = [('the rules', "PlanUpload keeps every region to the copy rules*"),      # doctest filters split at commas,
         ('the levels', "PlanUpload's levels follow one another*"),             # so each is the title up to its first
         ('the extents', "PlanUpload's extents are each level's*")]             # comma, then *
print('the three tests that sweep, built as JudgeTests builds them (-g, no -O), 5 runs each:')
for name, title in tests:
    worst = 0.0
    for _ in range(5):
        before = resource.getrusage(resource.RUSAGE_CHILDREN)
        r = subprocess.run([exe, '-tc=' + title], capture_output=True, text=True)
        after = resource.getrusage(resource.RUSAGE_CHILDREN)
        if r.returncode != 0 or 'test cases:    1 |    1 passed' not in r.stdout: sys.exit(f'{title}: did not pass\n{r.stdout}')
        worst = max(worst, (after.ru_utime - before.ru_utime) + (after.ru_stime - before.ru_stime))
    print(f'  {name + ":":13s}' + ('under 0.1 s of CPU time a run' if worst < 0.1 else f'{worst:.2f} s of CPU time, the slowest run'))
EOF
rm -rf "$B"
