#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 126's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/126a or Apps/126b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
# With names given, only those variants: bash appvariants.sh NAME... >> appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants126
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/126$2/expected.spec" "$d/"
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
    grep -hs "INFO  *\(Pebbles\|Beacon\)  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    # The captures the page shows: kept here, and copied to the course's lessons/images as 126-NAME.png.
    case "$1" in
        reference-a|reference-b|a03-no-rotation|a13-uniform-hemisphere|b04-shadow-past-lamp|b20-groups-rounded-down)
            if [[ -f "$d/Output/RunApps/capture.png" ]]; then
                cp "$d/Output/RunApps/capture.png" "$HERE/$1.png"
                cp "$d/Output/RunApps/capture.png" "$COURSE/lessons/images/126-$1.png"
            fi ;;
    esac
    # App A's bar, read from the capture: how far it is filled, along row 245 (the bar is (245, 158, 41)).
    if [[ "$2" == a && -f "$d/Output/RunApps/capture.png" ]]; then
        python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]).convert('RGB'); n = 0
while n < im.width and all(abs(a - b) <= 3 for a, b in zip(im.getpixel((n, 245)), (245, 158, 41))): n += 1
print('the bar: filled through x = %d' % (n - 1) if n else 'the bar: not filled at all')" "$d/Output/RunApps/capture.png"
    fi
    # App A's grain, as the check "Four frames' layers are averaged" measures it (shadertool's region spread: the
    # standard deviation of (r + g + b) / 3 / 255 over x 244 to 259, y 132 to 143), printed whether it passes or not.
    if [[ "$2" == a && -f "$d/Output/RunApps/capture.png" ]]; then
        python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]).convert('RGB')
v = [sum(im.getpixel((x, y))) / 765.0 for y in range(132, 144) for x in range(244, 260)]
m = sum(v) / len(v)
print('the grain: region (244, 132) to (260, 144), spread %.4f' % max(0.0, sum(a * a for a in v) / len(v) - m * m) ** 0.5)" "$d/Output/RunApps/capture.png"
    fi
    # App B's bar, read from the capture: how far it is filled, along row 4 (the bar is (255, 219, 76)).
    if [[ "$2" == b && -f "$d/Output/RunApps/capture.png" ]]; then
        python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]).convert('RGB'); n = 0
while n < im.width and all(abs(a - b) <= 2 for a, b in zip(im.getpixel((n, 4)), (255, 219, 76))): n += 1
print('the bar: filled through x = %d' % (n - 1) if n else 'the bar: not filled at all')" "$d/Output/RunApps/capture.png"
    fi
    rm -rf "$d/Build" "$d/Output"   # the disk is shared: nothing of a variant is kept but its lines above
}

if [[ $# -gt 0 ]]; then
    for name in "$@"; do run "$name" "${name:0:1}" "$HERE/variants/$name.patch"; done
    exit 0
fi
python3 -c "
import json, sys
print('the validation layer:', json.load(open(sys.argv[1] + '/VkLayer_khronos_validation.json'))['layer']['api_version'], 'from', sys.argv[1])" "$VK_LAYER_PATH"
run reference-a a ""
run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
