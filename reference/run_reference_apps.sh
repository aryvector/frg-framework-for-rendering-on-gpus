#!/usr/bin/env bash
# run_reference_apps.sh <course root> [lesson or app ...]      e.g. 56, or 56a
#
# Runs the reference apps through the course's real RunApps.sh, on a scratch copy of the course, so the course
# itself is never touched. The scratch copy gets the reference framework exactly as verify_engine.sh assembles it —
# the course's headers with the reference template headers laid over them, refimpl.cpp in frg/src — then each app
# lesson's two finished apps (reference_apps/NNa/Source and NNb/Source, written from the step-marked answers by
# tools/make_reference_apps.py) in Apps/NNa/Source and Apps/NNb/Source. Every app lesson has its two apps now (23 November);
# the older single-app path below (reference_apps/lessonNN in apps/lessonNN) is used by no lesson. The six lessonNN
# folders still in reference_apps are the old apps' shaders that Lessons 62, 97, 120, 121 and 122's measurements read.
# A reference app passes only if RunApps reports all five stages passed: what a learner following the README would see.
# Prints one line per lesson, then "k of n reference apps passing"; exit 0 only if all pass.
set -u
B=$(cd "$(dirname "$0")" && pwd)
[[ -n "${1:-}" && -f "$1/RunApps.sh" ]] || { echo "  usage: run_reference_apps.sh <course root> [lesson or app ...]"; exit 2; }
C=$(cd "$1" && pwd); shift
# First the rule every app keeps (25 November): no FRG_ macro, no standard header of its own (Common brings them).
python3 "$C/tools/check_app_sources.py" --sources-only "$B/reference_apps" "$B/lessons" > /dev/null || { python3 "$C/tools/check_app_sources.py" --sources-only "$B/reference_apps" "$B/lessons" | tail -20; echo "  an app source breaks the rule above: no apps run"; exit 1; }
W=$(mktemp -d)/course; mkdir -p "$W"
(cd "$C" && tar --exclude='./frg/build' --exclude='./apps/*/build' --exclude='./Apps/*/Build' --exclude='./Apps/*/Output' --exclude='./Apps/.frg' -cf - .) | (cd "$W" && tar -xf -)
cp -r "$B/engine_reference/include/." "$W/frg/include/"
find "$W/frg/src" -name '*.cpp' -delete; cp "$B/engine_reference/refimpl.cpp" "$W/frg/src/"
export FRG_NO_RECORD=1
LESSONS=("$@"); EXPLICIT=("$@")            # lessons named on the command line: then only those, and no exerciser
if [[ ${#LESSONS[@]} -eq 0 ]]; then
    # Every lesson with an app: the two-app ones (reference_apps/NNa), then the older single apps not yet replaced.
    for D in "$B"/reference_apps/[0-9]*a/Source; do [[ -d "$D" ]] && LESSONS+=("$(basename "$(dirname "$D")" | sed 's/a$//')"); done
    for D in "$B"/reference_apps/lesson*/; do
        n=$(basename "$D" | sed 's/lesson//'); [[ -d "$D" && ! -d "$B/reference_apps/${n}a/Source" ]] && LESSONS+=("$n")
    done
fi
PASS=0; TOTAL=0
# TestEngine's crash report and sanitize mode, on the reference engine with a fault switched on (the CXX variable carries it).
if [[ ${#EXPLICIT[@]} -eq 0 ]]; then
    # A report's own line, never a bare word: sanitize mode's banner says "building with AddressSanitizer", so a check for the word
    # alone failed every clean run and passed every missed overflow (found 28 September).
    fault() {   # name, extra define, TestEngine arguments, what the output must show
        TOTAL=$((TOTAL + 1)); local log="$W/fault_$TOTAL.log"
        (cd "$W/frg" && CXX="g++ $2" ./TestEngine.sh $3) > "$log" 2>&1; local rc=$?
        if [[ "$4" == "clean" ]]; then
            if [[ $rc -eq 0 ]] && ! grep -qE "ERROR: AddressSanitizer|runtime error:" "$log"; then PASS=$((PASS + 1)); echo "  TestEngine, $1: passed"; else echo "  TestEngine, $1: FAILED"; tail -8 "$log" | sed 's/^/      /'; fi
        elif grep -q "$4" "$log"; then PASS=$((PASS + 1)); echo "  TestEngine, $1: passed"
        else echo "  TestEngine, $1: FAILED — expected \"$4\""; tail -8 "$log" | sed 's/^/      /'; fi
    }
    fault "a crash is reported as a crash" "-DFRG_REFERENCE_CRASH" "5" "crashed"
    fault "sanitize finds a heap overflow" "-DFRG_REFERENCE_OVERFLOW" "5 sanitize" "ERROR: AddressSanitizer: heap-buffer-overflow"
    fault "sanitize passes the correct engine" "" "5 sanitize" "clean"
    # Every lesson's tests, the GPU tests among them, against the reference engine (added 28 September). A skipped test fails the
    # check when a device is present; on a machine without one the skips are expected and said so.
    TOTAL=$((TOTAL + 1)); slog="$(mktemp)"
    (cd "$W/frg" && ./TestEngine.sh $(ls "$W"/frg/tests | sed -n 's/^Test\([0-9]*\).*/\1/p' | sort -n | tail -1) upto) > "$slog" 2>&1; src=$?
    sline="$(grep -E ' passing' "$slog" | tail -1)"
    if [[ $src -eq 0 ]] && ! grep -q "skipped: no Vulkan device" "$slog"; then PASS=$((PASS + 1)); echo "  TestEngine, every lesson on this GPU: passed -$sline"
    else echo "  TestEngine, every lesson on this GPU: FAILED -$sline"; grep -E "FAILED|CRASHED|skipped: no Vulkan device" "$slog" | head -20 | sed 's/^/      /'; fi
fi
# The engine exerciser first: every part of the object layer, built with RunApps' own flags and shaderc detection.
if [[ -f "$B/reference_apps/exerciser/main.cpp" && ${#EXPLICIT[@]} -eq 0 ]]; then
    TOTAL=$((TOTAL + 1))
    SD=""; SL=""
    if [[ -n "${VULKAN_SDK:-}" && -f "$VULKAN_SDK/include/shaderc/shaderc.hpp" ]]; then SD="-DFRG_HAS_SHADERC=1"; SL="-L$VULKAN_SDK/lib -Wl,-rpath,$VULKAN_SDK/lib -lshaderc_shared"
    elif [[ -f /usr/include/shaderc/shaderc.hpp || -f /usr/local/include/shaderc/shaderc.hpp ]]; then SD="-DFRG_HAS_SHADERC=1"; SL="-lshaderc"; fi
    VKL="-lvulkan"; [[ -n "${VULKAN_SDK:-}" ]] && VKL="-L$VULKAN_SDK/lib -lvulkan"
    if (cd "$W" && g++ -std=c++20 -O1 -g $SD "$B/reference_apps/exerciser/main.cpp" frg/src/*.cpp -Ifrg/include -Ifrg/third_party $VKL $SL -o exerciser) > "$W/exerciser_build.log" 2>&1; then
        if (cd "$W" && ./exerciser) > "$W/exerciser.log" 2>&1; then PASS=$((PASS + 1)); echo "  the exerciser: all areas passed"
            grep -E " (PASS|SKIPPED)" "$W/exerciser.log" | sed 's/^/  /'          # every area, so a report shows what ran and what was skipped
        else echo "  the exerciser: FAILED"; grep -vE " INFO | DEBUG " "$W/exerciser.log" | head -30 | sed 's/^/    /'; fi
    else echo "  the exerciser: FAILED to build"; grep -E "error|undefined" "$W/exerciser_build.log" | head -20 | sed 's/^/    /'; fi
fi
# Each app lesson's two apps: the finished app's Source/ (reference_apps/NNa and NNb: the answer as it stands after the
# app's last step) laid into the scratch course's Apps/NNa and Apps/NNb, beside the course's own README.md and
# expected.spec, then RunApps on it. A lesson not yet in that form keeps its one older app (reference_apps/lessonNN).
for N in "${LESSONS[@]}"; do
    IDS=()
    if [[ "$N" =~ ^[0-9]+[ab]$ ]]; then IDS=("$N")
    else for X in a b; do [[ -d "$B/reference_apps/$N$X/Source" ]] && IDS+=("$N$X"); done; fi
    if [[ ${#IDS[@]} -eq 0 ]]; then
        SRC="$B/reference_apps/lesson$N"
        if [[ ! -d "$SRC" ]]; then echo "  lesson $N: no reference app"; TOTAL=$((TOTAL + 1)); continue; fi
        mkdir -p "$W/apps/lesson$N"; cp -r "$SRC"/. "$W/apps/lesson$N/"
        IDS=("$N")
    fi
    for ID in "${IDS[@]}"; do
        if [[ "$ID" =~ [ab]$ ]]; then
            SRC="$B/reference_apps/$ID/Source"
            if [[ ! -d "$SRC" || ! -d "$W/Apps/$ID" ]]; then echo "  app $ID: no reference app, or no Apps/$ID in the course"; TOTAL=$((TOTAL + 1)); continue; fi
            rm -rf "$W/Apps/$ID/Source"; cp -r "$SRC" "$W/Apps/$ID/Source"
        fi
        LOG="$W/refapp_$ID.log"
        (cd "$W" && ./RunApps.sh "$ID") > "$LOG" 2>&1
        TOTAL=$((TOTAL + 1))
        if grep -q "All five stages passed" "$LOG"; then PASS=$((PASS + 1)); echo "  app $ID: all five stages passed"
        else
            STAGE=$(grep "^\[[0-9]/5\]" "$LOG" | tail -1)          # [^\n] in a bracket means "not \ or n": it cut "building" to "buildi"
            echo "  app $ID: FAILED at ${STAGE:-stage ?}"; grep -v "^\[[0-9]/5\]" "$LOG" | sed '/^\s*$/d' | head -12 | sed 's/^/      /'
        fi
    done
done
echo "  $PASS of $TOTAL reference apps passing   (scratch copy: $W)"
[[ $PASS -eq $TOTAL && $TOTAL -gt 0 ]]
