#!/usr/bin/env bash
# Lesson 136, App A as it is, built once against the reference framework and run as RunApps runs it with only --frames
# changed: the darts' region of the checks (8, 120) to (136, 248), its mean brightness, four times that (an estimate of
# pi), and its spread, against sqrt(0.785 x 0.215 / (4 x frames)).  bash play.sh > play.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/play136
rm -rf "$WORK"; mkdir -p "$WORK"
source /opt/vulkan14/env.sh
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$WORK" > /dev/null
cp /home/you/gpud-course/Apps/136a/expected.spec "$WORK/"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$WORK" --build-only > /dev/null 2>&1 || { echo "App A does not build"; exit 1; }
echo "frames  darts a pixel  mean    4 x mean  spread  sqrt(0.785 x 0.215 / darts)"
for f in 1 4 16 64 256; do
    o=$WORK/out-$f; mkdir -p "$o"
    flock /tmp/work-0/app.lock "$WORK/Build/app" --output_folder "$o" --output_image "$o/capture.png" \
        --width 512 --height 256 --frames "$f" > "$o/log" 2>&1 || { echo "  --frames $f: the run failed"; continue; }
    python3 - "$o/capture.png" "$f" <<'PY'
import sys, math
from PIL import Image
px = Image.open(sys.argv[1]).convert('RGB').load(); f = int(sys.argv[2])
v = [sum(px[x, y]) / 765 for y in range(120, 248) for x in range(8, 136)]
m = sum(v) / len(v); sd = (sum((a - m) ** 2 for a in v) / len(v)) ** 0.5
print(f"{f:6d}  {4 * f:13d}  {m:.4f}  {4 * m:.4f}    {sd:.4f}  {math.sqrt(0.785 * 0.215 / (4 * f)):.4f}")
PY
done
rm -rf "$WORK"
