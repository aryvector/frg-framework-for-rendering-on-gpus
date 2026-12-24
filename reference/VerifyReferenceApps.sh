#!/usr/bin/env bash
# VerifyReferenceApps.sh <course folder> [lesson or app ...]
#
# Runs the reference apps through the course's real RunApps.sh, on a scratch copy of the course in
# ${TMPDIR:-/tmp}/frg_reference_apps, so your course folder is never touched. The Linux twin of VerifyReferenceApps.bat:
# the scratch copy gets the reference template headers laid over the course's and refimpl.cpp in frg/src/Reference, then
# each finished app, reference_apps/NNa/Source, in Apps/NNa/Source. A reference app passes only if RunApps reports all
# five stages passed. Without a lesson, TestEngine's crash report and sanitize mode, every lesson's tests and the engine
# exerciser run first. Called by VerifyLinux.sh --references (test 22); runs on its own too.
bundle=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
if [[ ! -x ${1:-}/RunApps.sh ]]; then echo "  usage: VerifyReferenceApps.sh <course folder> [lesson or app ...]"; exit 2; fi
course=$(cd "$1" && pwd); shift
scratch=${TMPDIR:-/tmp}/frg_reference_apps
logs=$scratch.logs
echo "  scratch copy: $scratch"
rm -rf "${scratch:?}" "${logs:?}"; mkdir -p "$scratch" "$logs"
for f in "$course"/* "$course"/.[!.]*; do
    case ${f##*/} in lessons|fixit|progress) ;; *) [[ -e $f ]] && cp -r --reflink=auto "$f" "$scratch/" ;; esac
done
rm -rf "$scratch/frg/build" "$scratch/shadertool/build" "$scratch/Apps/.frg"
find "$scratch/frg/src" -name '*.cpp' -delete      # the headers in src/ are the course's
mkdir -p "$scratch/frg/src/Reference"
cp -r "$bundle/engine_reference/include/." "$scratch/frg/include/"
cp "$bundle/engine_reference/refimpl.cpp" "$scratch/frg/src/Reference/"
export FRG_NO_RECORD=1
pass=0 total=0
cd "$scratch" || exit 2

# fault <name> <define> <TestEngine's arguments> <the text the output must show, or "clean">
fault() {
    local log="$logs/fault_$((++total)).txt" rc
    # A compiler of its own name for each fault: TestEngine.sh compiles everything again when the compiler changes.
    local cxx=$logs/c++$total
    printf '#!/bin/sh\nexec %s %s "$@"\n' "${CXX:-g++}" "$2" > "$cxx"; chmod +x "$cxx"
    CXX=$cxx frg/TestEngine.sh $3 > "$log" 2>&1; rc=$?
    # A report's own line, never the bare word: sanitize mode's banner says "building with AddressSanitizer".
    if [[ $4 == clean ]] && { (( rc )) || grep -qE 'ERROR: AddressSanitizer|runtime error:' "$log"; } || { [[ $4 != clean ]] && ! grep -qF "$4" "$log"; }; then
        echo "  TestEngine, $1: FAILED - it said:"; cat "$log"; return
    fi
    ((pass++)); echo "  TestEngine, $1: passed"
}
suite() {
    ((total++))
    frg/TestEngine.sh 151 upto > "$logs/suite.txt" 2>&1; local rc=$? line
    line=$(grep ' passing' "$logs/suite.txt" | tail -1)
    # A skipped test is a failure of this check, not a pass: this machine has a GPU.
    if (( rc )) || grep -q 'skipped: no Vulkan device' "$logs/suite.txt"; then
        echo "  TestEngine, every lesson on this GPU: FAILED - $line"
        grep -E '^ *(FAILED|CRASHED)|skipped: no Vulkan device' "$logs/suite.txt"
        echo "  the full log: $logs/suite.txt"; return
    fi
    ((pass++)); echo "  TestEngine, every lesson on this GPU: passed -$line"
}
exerciser() {
    ((total++))
    . frg/EngineEnv.sh
    frg_find_compiler > /dev/null && frg_find_vulkan > /dev/null || { echo "  the exerciser: FAILED - no compiler or no Vulkan"; return; }
    if ! "$FRG_CXX" "${FRG_FLAGS[@]}" -Ifrg/include -isystem frg/third_party "${FRG_VK[@]}" "$bundle/reference_apps/exerciser/main.cpp" frg/src/Reference/*.cpp -o exerciser "${FRG_LINK[@]}" > "$logs/exerciser_build.txt" 2>&1; then
        echo "  the exerciser: FAILED to build - the compiler said:"; grep error "$logs/exerciser_build.txt"; return
    fi
    if ! ./exerciser > "$logs/exerciser.txt" 2>&1; then
        echo "  the exerciser: FAILED - it said:"; grep -vE ' (INFO|DEBUG) ' "$logs/exerciser.txt"; return
    fi
    ((pass++)); echo "  the exerciser: all areas passed"
    grep -E ' PASS| SKIPPED' "$logs/exerciser.txt"      # what ran and what was skipped
}
# run_app <app>: lays the finished app into the scratch course and runs it; its verdict is the last line of its own file.
run_app() {
    rm -rf "Apps/${1:?}/Source"
    cp -r "$bundle/reference_apps/$1/Source" "Apps/$1/Source"
    ./RunApps.sh "$1" > "$logs/app_$1.txt" 2>&1
}
apps() {
    local a
    (( $# )) || return 0
    # The first one builds the engine's objects, which every other app links; those then run four at a time.
    run_app "$1"
    for a in "${@:2}"; do
        while (( $(jobs -rp | wc -l) >= 4 )); do wait -n; done
        run_app "$a" &
    done
    wait
    for a; do
        ((total++))
        if grep -q 'All five stages passed' "$logs/app_$a.txt"; then ((pass++)); echo "  app $a: all five stages passed"
        else echo "  app $a: FAILED - RunApps said:"; cat "$logs/app_$a.txt"; echo; fi
    done
}

if (( ! $# )); then
    fault "a crash is reported as a crash" -DFRG_REFERENCE_CRASH "5" "the test crashed"
    fault "sanitize finds a heap overflow" -DFRG_REFERENCE_OVERFLOW "5 sanitize" "ERROR: AddressSanitizer"
    fault "sanitize passes the correct engine" "" "5 sanitize" clean
    suite
    exerciser
fi
ids=()
for d in "$bundle"/reference_apps/*[ab]/Source; do
    id=$(basename "$(dirname "$d")")
    [[ -d Apps/$id ]] || continue
    if (( $# )); then [[ " $* " == *" $id "* || " $* " == *" ${id%?} "* ]] || continue; fi
    ids+=("$id")
done
apps "${ids[@]}"
printf '\n  %s of %s reference apps passing\n' "$pass" "$total"
(( total && pass == total ))
