#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 117's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/117a or Apps/117b). First each app as it is, then every variant, then the options tried with values out of
# range.  bash appvariants.sh > appvariants.out 2>&1
# With names given, only those variants: bash appvariants.sh NAME... >> appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants117
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, then options for the app
    local name=$1 app=$2 patchfile=$3; shift 3
    local d=$WORK/$name
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$app" "$d" > /dev/null
    cp "$COURSE/Apps/117$app/expected.spec" "$d/"
    echo "==== $name"
    if [[ -n "$patchfile" ]]; then
        sed -n '1,2p' "$patchfile"
        (cd "$d" && patch -s -p1 < "$patchfile") || { echo "the patch does not apply"; return; }
    fi
    [[ $# -gt 0 ]] && echo "Options: $*"
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" "$@" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    # What the app itself logged (its category is its name), and every VUID the layer named, once each.
    grep -hs "INFO  *\(Sunflower\|Skyline\)  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    # The captures the page shows: kept here, and copied to the course's lessons/images as 117-NAME.png.
    case "$name" in
        reference-a|reference-b|a04-points-not-copied|a15-begin-end-swapped|b11-one-slot|b03-drones-reach-everything)
            if [[ -f "$d/Output/RunApps/capture.png" ]]; then
                cp "$d/Output/RunApps/capture.png" "$HERE/$name.png"
                cp "$d/Output/RunApps/capture.png" "$COURSE/lessons/images/117-$name.png"
            fi ;;
    esac
    rm -rf "$d/Build" "$d/Output"   # the disk is shared: nothing of a variant is kept but its lines above
}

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
run option-growth a "" --growth 10
run option-drones b "" --drones 13
