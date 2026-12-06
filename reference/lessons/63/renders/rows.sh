#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 63: which invocations of App A's tile share a subgroup on the course's GPU. Run a05 of appvariants.sh (each
# block coloured by its own subgroup's counts, not the tile's), at subgroups of 8 and of 4, and print tile (12, 29)'s
# 8 x 8 blocks as green counts (the green channel x 64 / 255, rounded), one row of blocks a line. The tile's points
# inside the green circle are 8, 8, 8, 8, 7, 4, 2, 0 a row (model63a.py; the figure "tile").   bash rows.sh > rows.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/rows63; rm -rf "$WORK"; mkdir -p "$WORK"
for size in 8 4; do
    d=$WORK/sg$size; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/63a/expected.spec "$d/"
    (cd "$d" && patch -s -p1 < "$HERE/variants/a05-own-subgroup-only.patch")
    env=(); [[ $size == 4 ]] && env=(LP_NATIVE_VECTOR_WIDTH=128 MESA_SHADER_CACHE_DISABLE=true)
    env "${env[@]}" flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" > "$d/refapp.out" 2>&1
    echo "a05 at llvmpipe's ${env[*]:-default vectors}: $(grep -h 'subgroups of' "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *Mosaic *//; s/ *Mosaic\.cpp:[0-9]*$//')"
    python3 -I - "$d/Output/RunApps/capture.png" <<'PY'
import sys
from PIL import Image
im = Image.open(sys.argv[1]).convert('RGB')
for gy in range(8):
    row = [round(im.getpixel((16 * 12 + 2 * gx + 1, 16 * 29 + 2 * gy + 1))[1] * 64 / 255) for gx in range(8)]
    print('  tile (12, 29), blocks of row', gy, ':', ' '.join(f'{v}' for v in row))
PY
done
