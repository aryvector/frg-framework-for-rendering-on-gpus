#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 85: the pictures the page describes and no RunApps run keeps.
#   1. Each app as it stands after Steps 10, 11, 16 and 17 (stage 3 stops RunApps there, so the app is run by hand, with
#      the options of its expected.spec): the capture is kept as lessons/images/85x-hand-step-K.png.
#   2. Variants whose picture the page compares with the finished app's: how many pixels of the capture differ, and
#      the rectangle that holds them.
#   bash pictures.sh > pictures.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=${WORK:-/tmp/work-0/pictures85}
mkdir -p "$WORK"
echo "the layer: $(vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/  */ /g')"
echo "the GPU: $(vulkaninfo --summary 2>/dev/null | grep -m1 deviceName | sed 's/.*= //')"

differ() {   # $1 and $2 two captures: the pixels that differ
    python3 - "$1" "$2" <<'PY'
import sys
from PIL import Image, ImageChops
a, b = (Image.open(p).convert('RGB') for p in sys.argv[1:3])
assert a.size == b.size, (a.size, b.size)
mask = ImageChops.difference(a, b).convert('L').point(lambda v: 255 if v else 0)
n = mask.histogram()[255]
box = mask.getbbox()
print(f'    pixels that differ: {n} of {a.size[0] * a.size[1]}' + (f', all within x {box[0]} to {box[2] - 1}, y {box[1]} to {box[3] - 1}' if box else ''))
PY
}

hand() {   # $1 app (a or b), $2 step: the app as after that step, run as stage 4 runs it
    local d=$WORK/$1-step-$2 args
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$1" "$d" "$2" > /dev/null
    echo "==== 85$1 as after Step $2, run by hand"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "    did not build"; return; }
    args=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$COURSE/Apps/85$1/expected.spec" | head -1)
    # shellcheck disable=SC2086
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/out" --output_image "$d/out/capture.png" $args > "$d/run.log" 2>&1
    echo "    options: $args; exit code $?; lines of ERROR or hazard in the log: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$d/run.log")"
    [[ -f "$d/out/capture.png" ]] || { echo "    no capture"; return; }
    cp "$d/out/capture.png" "$WORK/85$1-hand-step-$2.png"
    cp "$d/out/capture.png" "$COURSE/lessons/images/85$1-hand-step-$2.png"
    echo "    kept: lessons/images/85$1-hand-step-$2.png"
    rm -rf "$d/Build/app" "$d/out"
}

variant() {   # $1 name, $2 app, $3 a patch of variants/, or "sed" with $4 file and $5 expression; empty: the app as it is
    local d=$WORK/$1
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/85$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ "${3:-}" == sed ]]; then
        cp "$d/$4" "$d/before"; sed -i "$5" "$d/$4"
        diff "$d/before" "$d/$4" | grep '^[<>]' | sed 's/^/    /'; rm "$d/before"
    elif [[ -n "${3:-}" ]]; then
        sed -n '1p' "$3" | sed 's/^/    /'
        (cd "$d" && patch -s -p1 < "$3") || { echo "    the patch does not apply"; return; }
    fi
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E "passing|FAILED|exit code" | sed 's/^ */    /'
    grep -hs "the culling kept" "$d/Build/run.log" | tail -1 | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//; s/^/    /'
    [[ -f "$d/Output/RunApps/capture.png" ]] || { echo "    no capture"; return; }
    cp "$d/Output/RunApps/capture.png" "$WORK/$1.png"
    [[ -n "${3:-}" ]] && differ "$WORK/reference-$2.png" "$WORK/$1.png"
    rm -rf "$d/Build/app" "$d/Output"
}

hand a 10
hand a 11
echo "==== Step 10's picture against Step 11's"
differ "$WORK/85a-hand-step-10.png" "$WORK/85a-hand-step-11.png"
hand b 16
hand b 17

variant reference-a a
# Step 10's rule for back faces: the scene's pipeline with no face culled (the tally's pipeline is left as it is).
variant a-no-face-culled a sed Source/Belt.cpp '0,/SetCullMode(Pipelines::CullMode::Back)/s//SetCullMode(Pipelines::CullMode::None)/'
variant reference-b b
for name in b08-foot-as-centre b09-map-depth-kept b11-planes-of-standard-depth; do
    variant "$name" b "$HERE/variants/$name.patch"
done
