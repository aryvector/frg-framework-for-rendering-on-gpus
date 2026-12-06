#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# The whole test matrix of Lesson 52, kept as a run (Step 6's figure and Step 12's table are drawn from it): the
# reference tests (lessons/52/answer/MyTests.cpp), built by JudgeTests.sh against the reference engine as
# verify_judges.sh builds them, then every build (the correct PlanTexture and each planted bug) run in every world of
# judge.txt, as the judge runs them (validation layer above the pretend layer), printing every test that fails. The
# judge itself stops at the first world, and the first test, that catches a bug; this prints them all.
#   bash matrix.sh COURSE > matrix.out
set -u
C=$(cd "${1:-/home/you/gpud-course}" && pwd); H=${MAINTAINERS}; W=$(mktemp -d)
cp -r "$C" "$W/course"
cp -r "$H/engine_reference/include/." "$W/course/frg/include/"
find "$W/course/frg/src" -name '*.cpp' -delete      # frg/src/<Module>/<Name>.cpp: the reference stands in for them
cp "$H/engine_reference/refimpl.cpp" "$W/course/frg/src/Reference.cpp"
export FRG_PROGRESS_DIR="$W/progress"; mkdir -p "$FRG_PROGRESS_DIR/results"
for n in $(seq 1 200); do printf '{"kind":"engine","lesson":%d,"status":"pass"}' "$n" > "$FRG_PROGRESS_DIR/results/engine-$(printf %02d $n).json"; done
D=$(ls -d "$W/course/testing/52"-*/ | head -1); D=${D%/}
cp "$H/lessons/52/answer/MyTests.cpp" "$D/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 52 > "$W/judge.txt" 2>&1) || { echo "the judge did not pass:"; tail -5 "$W/judge.txt"; exit 1; }
BIN="$D/build/bin"; LAYER="$D/build/layer"
# VK_LAYER_PATH, where set (env.sh sets it), makes the loader ignore VK_ADD_LAYER_PATH: the layer goes in both.
[[ -n "${VK_LAYER_PATH:-}" ]] && export VK_LAYER_PATH="$LAYER:$VK_LAYER_PATH"
mapfile -t TITLES < <(sed -n 's/^FRG_TEST("\([^"]*\)".*/\1/p' "$D/MyTests.cpp")
echo "== the reference tests, T1 to T${#TITLES[@]} in MyTests.cpp's order"
for i in "${!TITLES[@]}"; do echo "  T$((i + 1)) ${TITLES[$i]}"; done
mapfile -t WORLDS < <(sed -n 's/^world: *\([^ |]*\) *|[^|]*| *\(.*\)$/\1|\2/p' "$D/judge.txt")
echo "== the tests that fail, each build in each world ('-': none)"
printf '  %-6s' "build"; for w in "${WORLDS[@]}"; do printf '%-26s' "${w%%|*}"; done; echo
declare -A CAUGHT
cd "$W/course/frg"
for exe in good $(cd "$BIN" && ls [0-9][0-9] | sort); do
    printf '  %-6s' "$exe"
    for w in "${WORLDS[@]}"; do
        id=${w%%|*}; pretend=${w#*|}
        if [[ -z "$pretend" ]]; then env=(env -u VK_ADD_LAYER_PATH -u VK_INSTANCE_LAYERS -u FRG_PRETEND)
        else env=(env VK_ADD_LAYER_PATH="$LAYER" VK_INSTANCE_LAYERS="VK_LAYER_KHRONOS_validation:VK_LAYER_FRG_pretend" FRG_PRETEND="$pretend"); fi
        out=$(FRG_NO_RECORD=1 "${env[@]}" "$BIN/$exe" -r=plain --frg-isolate -ts=L52 2>&1)
        failed=""
        for i in "${!TITLES[@]}"; do
            if grep -qF "  FAILED   ${TITLES[$i]}" <<< "$out" || grep -qF "  CRASHED  ${TITLES[$i]}" <<< "$out"; then failed+="T$((i + 1)) "; fi
        done
        [[ -n "$failed" && "$exe" != good ]] && CAUGHT[$id]+="$exe "
        printf '%-26s' "${failed:--}"
    done
    echo
done
echo "== the bugs caught in each world"
for w in "${WORLDS[@]}"; do id=${w%%|*}; echo "  $id: ${CAUGHT[$id]:-none}"; done
rm -rf "$W"
