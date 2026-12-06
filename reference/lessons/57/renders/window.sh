#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 57's two finished apps on the window path, without a display: --headless_surface (VK_EXT_headless_surface)
# makes the framework use a surface, a swapchain and its images as the targets, as --window does, and present them.
# Each capture is then checked against the app's expected.spec; the apps' log lines of their groups are kept; and
# 57b's histogram is counted again from its capture.  bash window.sh > window.out 2>&1
set -u
echo "validation layer: $(grep -o '"api_version": "[0-9.]*"' "$VK_LAYER_PATH/VkLayer_khronos_validation.json")"
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/window57; rm -rf "$W"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/57$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "57$x did not build"; continue; }
    echo "==== 57$x --headless_surface"
    flock /tmp/work-0/app.lock "$d/Build/app" --headless_surface --output_folder "$d/out" \
        --output_image "$d/out/capture.png" > "$d/run.log" 2>&1
    echo "exit code $?"
    grep -E "Instance created|runs on|the sweep:|the glow:|the picture:" "$d/run.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    # Counted as RunApps.sh counts them, and as the framework logs a layer message (ERROR, category Validation).
    echo "validation messages and hazards: $(grep -c -E 'ERROR +Validation|Validation Error|SYNC-HAZARD|hazard detected' "$d/run.log")"
    (cd "$C" && ./shadertool.sh --check-image "$d/out/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
done
# The histogram the bars of 57b show, from its capture: the picture lies at (21, 16), 470 x 250, at its own size, and a
# pixel's bin is (r + g + b) / 12 of its bytes.
python3 - "$W/b/out/capture.png" <<'PY'
import sys
from PIL import Image
im = Image.open(sys.argv[1]).convert('RGB')
bins = [0] * 64
for y in range(16, 266):
    for x in range(21, 491):
        r, g, b = im.getpixel((x, y))
        bins[(r + g + b) // 12] += 1
print('==== 57b: the picture\'s histogram, from the capture')
print('pixels:', sum(bins), '; the largest bin:', max(range(64), key=lambda k: bins[k]), 'with', max(bins))
print('bins 0 to 5:', bins[0:6], '; bins 57 to 59:', bins[57:60], 'together', sum(bins[57:60]))
PY
