#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 115: seven more measurements of the two finished reference apps, each with one change, built and run with
# the reference framework as appvariants.sh does (frgtools/refapp.sh).  bash more.sh > more.out 2>&1
#   a-depth, a-not-walked: the app is built and run without RunApps' stages, and pixels of its capture are printed.
#   the others: the five stages, as in appvariants.out. b-one-bottom-level's capture is kept as b11-one-bottom-level.png.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/more115
rm -rf "$WORK"; mkdir -p "$WORK"
echo "validation layer: $(python3 -c "import json,os,glob
for d in os.environ.get('VK_LAYER_PATH','').split(':'):
    for f in glob.glob(d + '/VkLayer_khronos_validation.json'): print(json.load(open(f))['layer']['api_version'], f)" | head -1)"

change() {   # $1 the app's folder, $2 a file under Source/, $3 the text there exactly once, $4 what replaces it
    python3 - "$1/Source/$2" "$3" "$4" <<'PY'
import sys
path, old, new = sys.argv[1:]
text = open(path).read()
if text.count(old) != 1: sys.exit(f'{path}: the text to change is there {text.count(old)} times')
open(path, 'w').write(text.replace(old, new))
PY
}
fresh() {    # $1 name, $2 app (a or b), $3 the change in words
    d=$WORK/$1; rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/115$2/expected.spec" "$d/"
    echo "==== $1"; echo "Change: $3"
}
stages() {   # the five stages, as appvariants.sh prints them
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
}
alone() {    # built, then run as stage 4 runs it, with no check of the shader or the picture
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "did not build"; return 1; }
    mkdir -p "$d/Output/RunApps"
    timeout 300 "$d/Build/app" --output_folder "$d/Output/RunApps" --output_image "$d/Output/RunApps/capture.png" > "$d/Build/run.log" 2>&1
    # FRG logs each of the layer's errors as "HH:MM:SS.mmm  ERROR    Validation ..." (1.3.275's own text says "Validation Error")
    echo "exit code: $?, validation errors: $(grep -c -E 'ERROR +Validation|Validation Error' "$d/Build/run.log")"
}

fresh a-depth a "the pixel's colour is t / reach, the hit's depth between the planes, in all three channels"
change "$d" Shaders/chain.comp 'colour = mix(lit, kSky, 0.85 * t / reach);' 'colour = vec3(t / reach);'
alone && python3 - "$d/Output/RunApps/capture.png" <<'PY'
import sys
from PIL import Image
im = Image.open(sys.argv[1]).convert('RGB')
for x, y, what in ((209, 184, 'link 9, the far side'), (402, 379, 'link 2, the near side')):
    r, g, b = im.getpixel((x, y))
    print(f'pixel ({x}, {y}), {what}: rgb({r}, {g}, {b}), t / reach = {r} / 255 = {r / 255:.3f}')
PY
rm -rf "$d/Build" "$d/Output"

fresh a-not-walked a "no rayQueryProceedEXT: the query is never walked (appvariants' a03, which stage 3 stops before the app runs)"
change "$d" Shaders/chain.comp $'    while (rayQueryProceedEXT(query)) {}\n' ''
alone && python3 - "$d/Output/RunApps/capture.png" <<'PY'
import sys
from PIL import Image
im = Image.open(sys.argv[1]).convert('RGB')
colours = im.getcolors(1 << 20)
print(f'{im.width} x {im.height} pixels, {len(colours)} colour(s): ' + ', '.join(f'rgb{c} {n} times' for n, c in colours[:4]))
PY
rm -rf "$d/Build" "$d/Output"

fresh a-range-64 a "the push-constant range 64 bytes, not the 68 of Camera"
change "$d" Chain.cpp '.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Camera))' '.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 64u)'
stages; rm -rf "$d/Build" "$d/Output"

fresh b-one-bottom-level b "every record naming the sphere's bottom level (appvariants' b11), for its picture"
(cd "$d" && patch -s -p1 < "$HERE/variants/b11-one-bottom-level.patch") || echo "the patch does not apply"
stages
[[ -f "$d/Output/RunApps/capture.png" ]] && cp "$d/Output/RunApps/capture.png" "$HERE/b11-one-bottom-level.png" \
    && cp "$d/Output/RunApps/capture.png" "$COURSE/lessons/images/115-b11-one-bottom-level.png"
rm -rf "$d/Build" "$d/Output"

fresh b-range-12 b "Light is the glm::vec3 alone: a push-constant range of 12 bytes, and 12 bytes pushed"
change "$d" Planet.hpp $'        float     unused;\n' ''
change "$d" Planet.cpp 'const Light   light{LampPosition(), 0.f};' 'const Light   light{LampPosition()};'
stages; rm -rf "$d/Build" "$d/Output"

fresh b-no-aspect b "the ray's x not multiplied by the aspect"
change "$d" Shaders/planet.comp 'screen.x * aspect * kTanHalf' 'screen.x * kTanHalf'
stages; rm -rf "$d/Build" "$d/Output"

fresh b-y-added b "the ray's y added, not subtracted"
change "$d" Shaders/planet.comp '- screen.y * kTanHalf * up' '+ screen.y * kTanHalf * up'
stages; rm -rf "$d/Build" "$d/Output"
rm -rf "$WORK"
