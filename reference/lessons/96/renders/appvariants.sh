#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 96's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app (or in the state after the step its "Step:" line names), built and run as RunApps does (frgtools/refapp.sh: the
# reference framework, the five stages, the spec of Apps/96a or Apps/96b). First each app as it is, then every variant;
# last, two pictures set side by side (the sampler's own anisotropy against one sample).
#   bash appvariants.sh > appvariants.out 2>&1      (with names: only those, to append by hand)
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants96
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1 step=""
    mkdir -p "$d"
    [[ -n "$3" ]] && step=$(sed -n 's/^Step: //p' "$3")
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" $step > /dev/null
    cp "$COURSE/Apps/96$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '1,3{/^---/q;p}' "$3"
        # A variant that is a step's state as it is has no lines to change.
        if grep -q '^--- ' "$3"; then
            (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
        fi
    fi
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    # What the app logged of its scene, and every VUID the layer named, once each.
    grep -hs "Tiles .* materials and the missing\|Tiles .* tiles, \|Mosaic .* stones in a BC1\|Mosaic .* tesserae, " "$d/Build/run.log" \
        | tail -2 | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    # The reference captures, kept beside this file; a variant's picture, where it wrote one, counted against its
    # app's. Then the variant's binary and objects go: the disk is shared.
    case "$1" in
        reference-a|reference-b) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;;
        *) [[ -f "$d/Output/RunApps/capture.png" ]] && python3 "$HERE/unlike.py" "$HERE/reference-$2.png" "$d/Output/RunApps/capture.png" ;;
    esac
    rm -rf "$d/Build"
}

# With names given, only those variants (appended to appvariants.out by hand: bash appvariants.sh NAME... >> ...).
if [[ $# -gt 0 ]]; then
    for name in "$@"; do run "$name" "${name:0:1}" "$HERE/variants/$name.patch"; done
    exit 0
fi
run reference-a a ""
run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
echo "==== a35 against a30: the sampler's own anisotropy of 16 against no anisotropy, both one sample through textureGrad"
python3 "$HERE/unlike.py" "$WORK/a30-one-sample/Output/RunApps/capture.png" "$WORK/a35-sampler-anisotropy/Output/RunApps/capture.png"
