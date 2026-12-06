#!/usr/bin/env bash
# Lesson 132, App B: where the rays that leave the flat meet it again. The finished reference app (answer/b) built with
# the reference framework (frgtools/refapp.sh), run with --ray_start offset and --ray_start tmin; then the same app with
# the flat moved to a height of 0 (kHeight 0, the camera's eye 1.6 above it), and with the flat at 3,000 but level
# (kTilt 0), each run both ways. Each tmin picture is compared with the offset picture of the same app, pixel by pixel,
# in bands of rows.   bash grazing.sh > grazing.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
W=/tmp/work-0/grazing132; rm -rf "$W"; mkdir -p "$W"
source /opt/vulkan14/env.sh
for h in 3000 0 level; do
    d=$W/h$h
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
    if [[ $h == 0 ]]; then
        sed -i 's/constexpr float kHeight = 3000.f;/constexpr float kHeight = 0.f;/' "$d/Source/Saltflat.cpp"
        sed -i 's/const vec3  kEye      = vec3(0.0, 3001.6, 0.0);/const vec3  kEye      = vec3(0.0, 1.6, 0.0);/' "$d/Source/Shaders/camera.rgen"
    fi
    [[ $h == level ]] && sed -i 's/constexpr float kTilt   = -2.f;/constexpr float kTilt   = 0.f;/' "$d/Source/Saltflat.cpp"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > "$d/build.txt" 2>&1 || { echo "height $h: the build failed"; cat "$d/build.txt"; continue; }
    for s in offset tmin; do
        flock /tmp/work-0/app.lock "$d/Build/app" --width 512 --height 256 --ray_start $s --output_folder "$d/$s" \
            --output_image "$d/$s.png" > "$d/$s.log" 2>&1
        echo "$h, --ray_start $s: exit $?"
    done
    python3 - "$d/offset.png" "$d/tmin.png" "$h" <<'PY'
import sys
from PIL import Image
a = Image.open(sys.argv[1]).convert('RGB'); b = Image.open(sys.argv[2]).convert('RGB')
print(('the flat at 3000, level' if sys.argv[3] == 'level' else f'height {sys.argv[3]}') + ': pixels of the tmin picture that differ from the offset picture, by rows')
total = 0
for y0, y1 in ((0, 98), (98, 110), (110, 130), (130, 160), (160, 200), (200, 256)):
    n = sum(1 for y in range(y0, y1) for x in range(a.width) if a.getpixel((x, y)) != b.getpixel((x, y)))
    total += n
    print(f'  rows {y0:3d} to {y1 - 1:3d}: {n:6d} of {(y1 - y0) * a.width}')
print(f'  in all: {total} of {a.width * a.height}')
PY
done
cp "$W/h3000/tmin.png" "$HERE/132-b-tmin.png"; cp "$W/h0/tmin.png" "$HERE/132-b-tmin-height0.png"
rm -rf "$W"
