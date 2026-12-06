#!/usr/bin/env bash
# Lesson 107's two reference apps run by hand, as their READMEs say, each way RunApps does not run them: App A with
# each --mistake, App B without and with --guard. For each run: the exit code, what the app logged about its
# findings, the layer's warnings and errors, and what shadertool says of the picture against the app's
# expected.spec (which expects App A's run with --mistake count, and App B's without --guard).
#   bash byhand.sh > byhand.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/byhand107
rm -rf "$WORK"; mkdir -p "$WORK"
source /opt/vulkan14/env.sh

build() {   # $1 app (a or b)
    python3 /home/you/frgtools/unmark.py "$ANSWER/$1" "$WORK/$1" > /dev/null
    cp "$COURSE/Apps/107$1/expected.spec" "$WORK/$1/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$WORK/$1" --build-only > /dev/null
}
run() {     # $1 app, then the options
    local d=$WORK/$1; shift
    echo "==== App ${d##*/}: $*" | sed "s/App a/App A/; s/App b/App B/"
    rm -rf "$d/Output/byhand"; mkdir -p "$d/Output/byhand"
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output/byhand" --output_image "$d/Output/byhand/capture.png" "$@" > "$d/Build/byhand.log" 2>&1
    echo "exit code $?"
    grep -E "the draws read back|^[0-9:.]+ +INFO +Inspector +  |the shader printed" "$d/Build/byhand.log" | sed -E 's/^[0-9:.]+ +INFO +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    grep -E "^[0-9:.]+ +WARNING +Fireflies" "$d/Build/byhand.log" | sed -E "s/^[0-9:.]+ +WARNING +[A-Za-z]+ +/the app warns: /; s/ +[A-Za-z]+\.cpp:[0-9]+$//"
    grep -cE "^[0-9:.]+ +WARNING +Validation" "$d/Build/byhand.log" | sed "s/^/the layer's warnings: /"
    grep -cE "^[0-9:.]+ +ERROR +Validation" "$d/Build/byhand.log" | sed 's/^/the layer'"'"'s errors: /'
    (cd "$COURSE" && ./shadertool.sh --check-image "$d/Output/byhand/capture.png" --spec "$d/expected.spec") 2>&1 \
        | grep -E "FAILED|passing" | sed 's/^ *//; s/   Add --verbose.*//'
}

build a
run a --frames 2 --mistake count
run a --frames 2
cp "$WORK/a/Output/byhand/capture.png" "$WORK/none.png"
run a --frames 2 --mistake late
# The field, 384 x 384 from (64, 0): how many of its pixels differ between no mistake and late.
python3 - "$WORK/none.png" "$WORK/a/Output/byhand/capture.png" <<'PY'
import sys
from PIL import Image
a, b = (Image.open(p).convert('RGB').crop((64, 0, 448, 384)).tobytes() for p in sys.argv[1:3])
n = sum(1 for i in range(0, len(a), 3) if a[i:i + 3] != b[i:i + 3])
print(f"the field with --mistake late against the field with none: {n} of {384 * 384} pixels differ")
PY
build b
run b --frames 2
run b --frames 2 --guard
python3 - "$WORK/b/Output/byhand/capture.png" <<'PY'
import sys
from PIL import Image
im = Image.open(sys.argv[1]).convert('RGB')
for x, y in ((155, 232), (331, 320), (231, 476)):
    print(f"with --guard, pixel ({x}, {y}) is rgb{im.getpixel((x, y))}, and the pixel to its left rgb{im.getpixel((x - 1, y))}")
PY
run b --frames 2 --validation off

rm -rf "$WORK"
