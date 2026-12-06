#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 64's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/64a or Apps/64b). First each app as it is, then each at subgroups of 4, then every variant, then the runs more:
# three variants with the spec's stage-3 check they fail left out, so that stage 5 runs, and two at subgroups of 4.
#   bash appvariants.sh > appvariants.out 2>&1
# or in two parts, each a shorter wait on the shared lock (the same runs, in the same order):
#   bash appvariants.sh 1 > appvariants.out 2>&1; bash appvariants.sh 2 >> appvariants.out 2>&1
# (appvariants.out of 13 November: the two parts run at the same time, part 2 into a file of its own, then appended.)
# Part 3, added after the first two had run: b19 (both barriers of a pass left out), as it is and with the spec's
# barrier check left out:  bash appvariants.sh 3 >> appvariants.out 2>&1
# Subgroups of 4: llvmpipe with 128-bit vectors (LP_NATIVE_VECTOR_WIDTH=128) and Mesa's shader cache off
# (MESA_SHADER_CACHE_DISABLE=true), so that no shader compiled for 8-wide subgroups is reused.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants64
PART=${1:-all}
mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, $4 "sg4" for subgroups of 4, or "without:OpName" for the spec without that check
    local d=$WORK/$1
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/64$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '1,2p' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
    fi
    local env=()
    case "${4:-}" in
        sg4) env=(LP_NATIVE_VECTOR_WIDTH=128 MESA_SHADER_CACHE_DISABLE=true); echo "Run at: subgroups of 4 (${env[*]})" ;;
        without:*) python3 - "$d/expected.spec" "${4#without:}" <<'PY'
import sys
p, op = sys.argv[1], sys.argv[2]; blocks = open(p).read().split('\n\n')
open(p, 'w').write('\n\n'.join(b for b in blocks if not b.startswith('requires ' + op + '\n')))
PY
            echo "Spec: without its check 'requires ${4#without:}', so that the picture is checked" ;;
    esac
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    env "${env[@]}" flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    grep -hs -E "subgroups of|the step:|the GPU's sort" "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//'
    # The two references' captures, which models.sh compares with the CPU's pictures.
    case "$1" in reference-a|reference-b|reference-a-at-subgroups-of-4|reference-b-at-subgroups-of-4)
        cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;; esac
}

if [[ $PART == all || $PART == 1 ]]; then
    run reference-a a ""
    run reference-b b ""
    run reference-a-at-subgroups-of-4 a "" sg4
    run reference-b-at-subgroups-of-4 b "" sg4
    for p in "$HERE"/variants/a*.patch; do run "$(basename "$p" .patch)" a "$p"; done
fi
if [[ $PART == all || $PART == 2 ]]; then
    for p in "$HERE"/variants/b*.patch; do n=$(basename "$p" .patch); [[ $n == b19-* ]] || run "$n" b "$p"; done
    run a05-atomic-per-spark-picture a "$HERE/variants/a05-atomic-per-spark.patch" without:OpGroupNonUniformBallot
    run a06-bits-of-x-counted-picture a "$HERE/variants/a06-bits-of-x-counted.patch" without:OpGroupNonUniformBallotBitCount
    run b10-counted-with-add-picture b "$HERE/variants/b10-counted-with-add.patch" without:OpGroupNonUniformBallot
    run b11-32-subgroups-written-in-at-subgroups-of-4 b "$HERE/variants/b11-32-subgroups-written-in.patch" sg4
    run b12-place-from-local-index-at-subgroups-of-4 b "$HERE/variants/b12-place-from-local-index.patch" sg4
fi
if [[ $PART == all || $PART == 3 ]]; then
    run b19-no-barriers b "$HERE/variants/b19-no-barriers.patch"
    run b19-no-barriers-picture b "$HERE/variants/b19-no-barriers.patch" without:OpControlBarrier
fi
