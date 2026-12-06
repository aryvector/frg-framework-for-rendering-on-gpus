#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 127's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/127a or Apps/127b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
# With names given, only those variants: bash appvariants.sh NAME... >> appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants127
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, $4 an option for the app or empty
    local d=$WORK/$1
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/127$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '1,2p' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
    fi
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" ${4:-} 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    # What the app itself logged (its category is its name), and every VUID the layer named, once each.
    grep -hs "INFO  *\(Twins\|Divergence\)  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    # The captures the page shows: kept here, and copied to the course's lessons/images as 127-NAME.png.
    case "$1" in
        reference-a|reference-b|a10-balls-offset-0|a12-miss-records-swapped|b02-stored-at-lane|b05-ballot-after-branching)
            if [[ -f "$d/Output/RunApps/capture.png" ]]; then
                cp "$d/Output/RunApps/capture.png" "$HERE/$1.png"
                cp "$d/Output/RunApps/capture.png" "$COURSE/lessons/images/127-$1.png"
            fi ;;
    esac
    # App A's strip, read from the capture: the colour at each bar's foot and the tile's.
    if [[ "$2" == a && -f "$d/Output/RunApps/capture.png" ]]; then
        python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]).convert('RGB')
print('the strip: the upper bar %s, the lower bar %s, the tile %s' % (im.getpixel((24, 345)), im.getpixel((24, 370)), im.getpixel((568, 357))))" "$d/Output/RunApps/capture.png"
    fi
    rm -rf "$d/Build" "$d/Output"   # the disk is shared: nothing of a variant is kept but its lines above
}

if [[ $# -gt 0 ]]; then
    for name in "$@"; do
        if [[ $name == reference-b-seed-1 ]]; then run "$name" b "" "--seed 1"; continue; fi
        run "$name" "${name:0:1}" "$HERE/variants/$name.patch"
    done
    exit 0
fi
run reference-a a ""
run reference-b b ""
run reference-b-seed-1 b "" "--seed 1"   # App B as it is, with another seed for the shuffle
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
