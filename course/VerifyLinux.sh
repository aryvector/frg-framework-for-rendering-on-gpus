#!/usr/bin/env bash
# VerifyLinux.sh - runs every .sh in this course and records what happened: this is how to find out whether they work on
# your machine. The Linux twin of VerifyWindows.bat, with the same 27 tests.
#
#   ./VerifyLinux.sh
#   ./VerifyLinux.sh --references <folder>   also runs the maintainer's reference apps, spec checks and code review
#                                            (tests 22, 24 and 27). The folder is the repository's reference/.
#
# Output: linux-report.txt, in this folder. Nothing here changes your system. It may build into frg/build, which clean.sh
# removes, and it writes one text file. Each test in the report says what to expect; compare its output with that.
#
# MAINTENANCE: this is the single file that verifies every .sh in the course. When a script is added, add a test here;
# the coverage list at the end of the report names every script that no test runs.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
export FRG_NO_RECORD=1      # verifying never writes to your progress; test 15 uses a scratch folder
refs=
[[ ${1:-} == --reference* && -n ${2:-} ]] && refs=$(cd "$2" && pwd)
report=$PWD/linux-report.txt
work=$(mktemp -d); trap 'rm -r "${work:?}"' EXIT
line=------------------------------------------------------------
n=0 ran=""
section() { printf '%s\n%s\n%s\n' "${line//-/=}" "$1" "${line//-/=}"; }
# expect <title> <what to expect>, then a command given to try
expect() {
    ((n++))
    echo "[$n/27] $1"
    { echo; section "TEST $n - $1"; echo "Expect: $2" | fold -s -w 100; echo "$line"; } >> "$report"
}
try() { "$@" >> "$report" 2>&1 < /dev/null; echo "[exit code: $?]" >> "$report"; ran+=" $1"; }
say() { echo "$*" >> "$report"; }

echo "Writing report to $report"
{
    echo "FRG Linux verification report"; echo "Generated $(date '+%F %T')"; echo
    section "SECTION 1 - ENVIRONMENT"
    uname -srm; sed -n 's/^PRETTY_NAME=//p' /etc/os-release
    echo "VULKAN_SDK: [${VULKAN_SDK:-}]  session: ${XDG_SESSION_TYPE:-none}"
    for t in g++ clang++ cmake glslangValidator spirv-val clang-tidy vulkaninfo; do printf '  %-17s %s\n' $t "$(command -v $t || echo 'not found')"; done
    g++ --version 2>/dev/null | head -1
} > "$report" 2>&1

expect "frg/CheckSetup.sh" "a report of what is installed. It never fails."
try frg/CheckSetup.sh
expect "frg/EngineEnv.sh, which every build script reads" "the compiler, then the Vulkan flags; or clearly what is not installed."
try bash -c '. frg/EngineEnv.sh; frg_find_compiler && frg_find_vulkan && echo "  ${FRG_VK[*]} ${FRG_LINK[*]}"'; ran+=" frg/EngineEnv.sh"
expect "frg/TestEngine.sh list" "two lines naming the engine lessons and which have tests. No build."
try frg/TestEngine.sh list
expect "frg/TestEngine.sh 1, on an empty engine" "\"Not implemented yet: lesson 01 needs 9 functions\", all under UniqueHandle.hpp. A raw linker dump means the helper that sorts the list did not run."
try frg/TestEngine.sh 1
expect "frg/TestEngine.sh 2 - a shader lesson" "\"Lesson 02 is a shader lesson, with no engine tests\", then which lessons do have tests."
try frg/TestEngine.sh 2
expect "frg/TestEngine.sh abc" "a clear message that abc is not a lesson number."
try frg/TestEngine.sh abc
expect "frg/Review.sh" "clang-tidy's findings, or a clear message that clang-tidy is not installed, or that src/ is empty."
try frg/Review.sh
expect "clean.sh --dry-run" "lists what it WOULD remove and deletes nothing."
try ./clean.sh --dry-run
expect "frg/build.sh" "builds the app, or a clear message about what is missing."
try frg/build.sh
expect "frg/run.sh" "runs the built app, or says it has not been built."
try frg/run.sh
expect "RunApps.sh list" "names the apps that exist (56a 56b 57a ...). No build."
try ./RunApps.sh list
expect "RunApps.sh 62" "for app 62a, then app 62b, stage 1 reports clearly that frg/src is empty."
try ./RunApps.sh 62
expect "tools/course/frgcourse.sh help" "the helper builds, then its usage, exit code 0."
try tools/course/frgcourse.sh help
expect "OpenCourse.sh, answering" "a JSON object with results, manual and session."
./OpenCourse.sh 8321 --no-open > "$work/server.txt" 2>&1 & server=$!
for i in {1..50}; do (exec 3<>/dev/tcp/127.0.0.1/8321) 2>/dev/null && break; sleep 0.2; done
{
    exec 3<>/dev/tcp/127.0.0.1/8321 && printf 'GET /api/progress HTTP/1.0\r\nHost: localhost:8321\r\n\r\n' >&3 && head -c 700 <&3; echo; exec 3<&-
} >> "$report" 2>&1
pkill -P "$server" 2>/dev/null; kill "$server" 2>/dev/null; wait "$server" 2>/dev/null; ran+=" ./OpenCourse.sh tools/course/MyCopies.sh"
expect "recording a result" "two result files in a scratch folder: shader-02.json (pass) and app-56a.json (fail)."
export FRG_PROGRESS_DIR=$work/progress; unset FRG_NO_RECORD
echo 'void main() {}' > "$work/file.frag"
try tools/course/frgcourse.sh record shader 2 pass --passed 4 --file "$work/file.frag"
try tools/course/frgcourse.sh record app 56a fail --error "Stage 1: a test|recorded by VerifyLinux"
try tail -n +1 "$work"/progress/results/*.json
export FRG_NO_RECORD=1; unset FRG_PROGRESS_DIR
expect "shadertool.sh --check, on lesson 02's reference shader" "shadertool builds itself on first use, then \"4 of 4 passing\"."
printf '#version 450\nlayout(location = 0) out vec4 c;\nvoid main() { c = vec4(1.0, 128.0 / 255.0, 0.0, 1.0); }\n' > "$work/l02.frag"
try ./shadertool.sh --file "$work/l02.frag" --check shader-specs/lesson02.spec --out "$work/l02.png"
expect "frg/TestEngine.sh 21 - a later lesson, on an empty engine" "\"Not implemented yet. You asked for lesson 21; lesson 01 comes before it and is not finished\", then lesson 01's list, and one line counting the functions still missing up to lesson 21."
try frg/TestEngine.sh 21
expect "frg/TestEngine.sh 08 upto - a number the shell could read as octal" "the same kind of message, for lesson 01."
try frg/TestEngine.sh 08 upto
expect "frg/TestEngine.sh bonus - the harder problems" "a build, then \"Not implemented yet\" for lesson 01."
try frg/TestEngine.sh bonus
expect "practice/frame-debugger/build.sh, then the program on your GPU" "\"built practice\"; \"wrote ...png\" for --bug 0; then for --bug 3 --validate, \"validation: 0 messages\" - the mistake is legal Vulkan, so the layer must stay silent."
try practice/frame-debugger/build.sh
try practice/frame-debugger/practice --bug 0 --out "$work/p0.png"
try practice/frame-debugger/practice --bug 3 --validate --out "$work/p3.png"
expect "tools/verify/coopmat/VerifyCoopMat.sh" "the shaders compile, coopmat_check builds, and the report ends in \"ALL PASSED, cooperative path included\" - or \"PASSED, portable path only\" if the GPU does not list the 16 x 16 x 16 shape."
try tools/verify/coopmat/VerifyCoopMat.sh
expect "the reference apps, through RunApps.sh" "with --references, three TestEngine checks, \"every lesson on this GPU: passed\", the exerciser, and every reference app passing all five stages, on a scratch copy of this course."
if [[ -n $refs ]]; then try "$refs/VerifyReferenceApps.sh" "$PWD"; else say "  skipped: run ./VerifyLinux.sh --references <folder> to include it."; fi
expect "shadertool's window mode: a window, frames presented, hot reload" "a window opens twice - briefly, then for 10 seconds while this test edits the shader three times. The log shows \"running\", then \"reloaded\", then a compile error with \"keeping previous shader\", then \"reloaded\" again."
if [[ -n ${WAYLAND_DISPLAY:-}${DISPLAY:-} ]]; then
    win() { printf '#version 450\nlayout(location = 0) out vec4 c;\nvoid main() { c = vec4(%s\n' "$1" > "$work/win.frag"; }
    win '1.0, 0.5, 0.0, 1.0); }'
    try ./shadertool.sh --file "$work/win.frag" --frames 120
    ./shadertool.sh --file "$work/win.frag" --seconds 10 >> "$report" 2>&1 < /dev/null & window=$!
    sleep 2; win '0.0, 0.5, 1.0, 1.0); }'; sleep 2; win '0.0, 0.5, 1.0 }'; sleep 2; win '0.2, 0.2, 0.2, 1.0); }'
    wait "$window"; say "[exit code: $?]"
else
    say "  skipped: no Wayland or X11 display here."
fi
expect "every lesson's spec on this GPU" "with --references, \"42 of 42 checks pass\"."
if [[ -n $refs ]]; then try "$refs/VerifySpecs.sh" "$PWD"; else say "  skipped: run ./VerifyLinux.sh --references <folder> to include it."; fi
expect "FixIt.sh 01a - a fixit, as shipped" "three stages, [1/3] building, [2/3] running, [3/3] judging; a FAIL line, and \"Not yet\", because the shipped code is the broken one."
try ./FixIt.sh 01a
expect "JudgeTests.sh 52 - a testing lesson, on an empty engine" "\"Lesson 52\", then that the tests run on your engine up to Lesson 51, which has not passed yet."
FRG_PROGRESS_DIR=$work/none try ./JudgeTests.sh 52
expect "frg/Review.sh on the reference engine, in test 22's scratch copy" "with --references, clang-tidy's lines, what the checks named mean, then a count of suggestions. No line names third_party or the Vulkan headers."
scratch=${TMPDIR:-/tmp}/frg_reference_apps
if [[ -n $refs && -x $scratch/frg/Review.sh ]]; then try "$scratch/frg/Review.sh"; else say "  skipped: run ./VerifyLinux.sh --references <folder> to include it."; fi

{
    echo; section "COVERAGE"
    echo "Every .sh file in the course, and whether a test above runs it. \"on purpose\" marks one no test runs because it"
    echo "changes your copy (GetNewLessons.sh runs git pull) or builds something else (a project of yours, an export)."
    echo "$line"
    while IFS= read -r f; do
        mark="NOT covered"
        [[ " $ran " == *" $f "* || " $ran " == *" ./$f "* ]] && mark="covered    "
        case $f in VerifyLinux.sh) mark="this script" ;; GetNewLessons.sh|RunProject.sh|frg/export/build.sh) mark="on purpose " ;; esac
        echo "  $mark  $f"
    done < <(find . -name '*.sh' -not -path './lessons/*' -not -path '*/build/*' | sed 's|^\./||' | sort)
    echo; section "END OF REPORT"
} >> "$report"
echo "$line"
echo " Done. Report written to $report"
