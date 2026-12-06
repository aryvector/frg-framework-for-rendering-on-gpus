#!/usr/bin/env bash
# Lesson 143's App A with 16 paths a pixel in place of 1024 (Step 19's "Try --samples 16"): the finished reference app
# (../answer/a, unmarked) built against the reference framework (frgtools/refapp.sh), run as RunApps runs it (the
# spec's args) with --samples 16, every region check's value (regions.py), and the picture kept as
# 143-a-samples16.png.  bash samples16.sh > samples16.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/samples143
rm -rf "$WORK"; mkdir -p "$WORK"
d=$WORK/a
mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
cp "$COURSE/Apps/143a/expected.spec" "$d/"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "143a did not build"; exit 1; }
ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
for n in 1024 16; do
    # shellcheck disable=SC2086
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/s$n.png" $ARGS --samples $n > /dev/null 2>&1 \
        || { echo "samples $n: exit $?"; continue; }
    printf 'samples %4s  ' "$n"; python3 "$HERE/regions.py" "$d/expected.spec" "$d/s$n.png"
    python3 - "$d/s$n.png" <<'PY'
# The grain: in the lit floor's region and the caustic's, each pixel's brightness against its neighbour's on the right.
import sys
from PIL import Image
im = Image.open(sys.argv[1]).convert('L')
for name, (x0, y0, x1, y1) in (('lit floor', (146, 190, 174, 200)), ('caustic', (282, 248, 300, 262))):
    v = [[im.getpixel((x, y)) / 255 for x in range(x0, x1)] for y in range(y0, y1)]
    d = [abs(r[i + 1] - r[i]) for r in v for i in range(len(r) - 1)]
    print(f'    {name}: mean step to the next pixel {sum(d) / len(d):.4f}, largest {max(d):.4f}')
PY
done
cp "$d/s16.png" "$HERE/143-a-samples16.png"
rm -rf "$WORK"
echo "samples16 exit 0"
