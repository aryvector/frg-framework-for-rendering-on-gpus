#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 131's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/131a or Apps/131b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
# With names given, only those variants: bash appvariants.sh NAME... >> appvariants.out 2>&1
# KEEP=DIR keeps every capture there as NAME.png (to choose and measure checks; not used for appvariants.out).
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants131
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/131$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '1,2p' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
    fi
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    # What the app itself logged (its category is its name), and every VUID the layer named, once each.
    grep -hs "INFO  *\(ClayCity\|Courtyard\)  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    [[ -n "${KEEP:-}" && -f "$d/Output/RunApps/capture.png" ]] && { mkdir -p "$KEEP"; cp "$d/Output/RunApps/capture.png" "$KEEP/$1.png"; }
    # The captures the page shows: kept here, and copied to the course's lessons/images as 131-NAME.png.
    case "$1" in
        reference-a|reference-b|a10-no-filter|a11-plain-gaussian)
            if [[ -f "$d/Output/RunApps/capture.png" ]]; then
                cp "$d/Output/RunApps/capture.png" "$HERE/$1.png"
                cp "$d/Output/RunApps/capture.png" "$COURSE/lessons/images/131-$1.png"
            fi ;;
    esac
    rm -rf "$d/Build" "$d/Output"   # the disk is shared: nothing of a variant is kept but its lines above
}

if [[ $# -gt 0 ]]; then
    for name in "$@"; do
        case "$name" in
            reference-?) run "$name" "${name: -1}" "" ;;
            *) run "$name" "${name:0:1}" "$HERE/variants/$name.patch" ;;
        esac
    done
    exit 0
fi
run reference-a a ""
[[ -d "$ANSWER/b" ]] && run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
