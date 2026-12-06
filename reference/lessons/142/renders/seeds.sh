#!/usr/bin/env bash
# Lesson 142's two apps with other random numbers: each finished reference app (../answer, unmarked) built once against
# the reference framework (frgtools/refapp.sh), then run as RunApps runs it (the spec's args) with --seed 1 to 10 and
# with its default, 142; every region check's value in each run (regions.py), and App B's three bar pixels. Then the
# default seed again with every value stored already rounded down to an 8-bit level, and rounded up, as a GPU may
# store a value that falls between two levels as either ("should round to nearest").  bash seeds.sh > seeds.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/seeds142
rm -rf "$WORK"; mkdir -p "$WORK"
show() {   # $1 spec, $2 picture: the regions, then any pixel check's colour
    python3 "$HERE/regions.py" "$1" "$2"
    python3 - "$1" "$2" <<'PY'
import sys
from PIL import Image
im = Image.open(sys.argv[2]).convert('RGB')
seen = [f'({w[1]}, {w[2]}) rgb{im.getpixel((int(w[1]), int(w[2])))}' for w in map(str.split, open(sys.argv[1])) if w[:1] == ['pixel']]
if seen: print('          pixels: ' + ', '.join(seen))
PY
}
for app in a b; do
    d=$WORK/$app
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" > /dev/null
    cp "$COURSE/Apps/142$app/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "142$app did not build"; exit 1; }
    ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
    echo "==== 142$app"
    for s in 142 $(seq 1 10); do
        # shellcheck disable=SC2086
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/seed.png" $ARGS --seed $s > /dev/null 2>&1 \
            || { echo "seed $s: exit $?"; continue; }
        printf 'seed %3s  ' "$s"; show "$d/expected.spec" "$d/seed.png"
    done
    shader=$(ls "$d"/Source/Shaders/*.comp)
    cp "$shader" "$WORK/shader.keep"
    for way in floor ceil; do
        # Every value the picture is given, rounded to a level first: the shader is compiled when the app runs.
        python3 - "$WORK/shader.keep" "$shader" "$way" <<'PY'
import re, sys
s = open(sys.argv[1]).read()
s, n = re.subn(r'imageStore\(picture, (pixel(?: \+ ivec2\(0, kRows\))?), vec4\((1\.0 - exp\(-after\)|vec3\(mean\)|vec3\(4\.0 \* error\)|inBar \? colour : vec3\(0\.08\)), 1\.0\)\);',
               lambda m: 'imageStore(picture, %s, vec4(%s((%s) * 255.0) / 255.0, 1.0));' % (m.group(1), sys.argv[3], m.group(2)), s)
assert n in (1, 3), n
open(sys.argv[2], 'w').write(s)
PY
        # shellcheck disable=SC2086
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/seed.png" $ARGS > /dev/null 2>&1 \
            || { echo "$way: exit $?"; continue; }
        printf '142 %-5s ' "$way"; show "$d/expected.spec" "$d/seed.png"
    done
done
rm -rf "$WORK"
echo "seeds exit 0"
