#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 63's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/63a or Apps/63b). First each app as it is, then each at subgroups of 4, then every variant, then three runs more:
# a05 at subgroups of 4, and a06 and b07 with the spec's barrier check left out, so that stage 5 runs.
#   bash appvariants.sh > appvariants.out 2>&1
# Subgroups of 4: llvmpipe with 128-bit vectors (LP_NATIVE_VECTOR_WIDTH=128) and Mesa's shader cache off
# (MESA_SHADER_CACHE_DISABLE=true), so that no shader compiled for 8-wide subgroups is reused.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants63
rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, $4 "sg4" for subgroups of 4, "nobarrier" for the spec without it
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/63$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '1,2p' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
    fi
    local env=()
    case "${4:-}" in
        sg4) env=(LP_NATIVE_VECTOR_WIDTH=128 MESA_SHADER_CACHE_DISABLE=true); echo "Run at: subgroups of 4 (${env[*]})" ;;
        nobarrier) python3 - "$d/expected.spec" <<'PY'
import sys
p = sys.argv[1]; blocks = open(p).read().split('\n\n')
open(p, 'w').write('\n\n'.join(b for b in blocks if not b.startswith('requires OpControlBarrier')))
PY
            echo "Spec: without its check 'requires OpControlBarrier', so that the picture is checked" ;;
    esac
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    env "${env[@]}" flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    grep -hs "subgroups of" "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//'
    # The two references' captures, which models.sh compares with the CPU's pictures.
    case "$1" in reference-a|reference-b) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;; esac
    rm -rf "$d"   # the build and the capture are not kept: disk
}

run reference-a a ""
run reference-b b ""
run reference-a-at-subgroups-of-4 a "" sg4
run reference-b-at-subgroups-of-4 b "" sg4
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
run a05-own-subgroup-only-at-subgroups-of-4 a "$HERE/variants/a05-own-subgroup-only.patch" sg4
run a06-no-barrier-picture a "$HERE/variants/a06-no-barrier.patch" nobarrier
run b07-no-barriers-picture b "$HERE/variants/b07-no-barriers.patch" nobarrier
