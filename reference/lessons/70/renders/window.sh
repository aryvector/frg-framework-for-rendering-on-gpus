#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 70's two finished apps on the window path, without a display: --headless_surface (VK_EXT_headless_surface)
# makes the framework use a surface, a swapchain and its images as the targets, as --window does, and present them.
# Each runs the frames of its spec's args line (3 and 2), and its capture is checked against its expected.spec.
#   bash window.sh > window.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/window70; rm -rf "$W"
vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/^/the layer found: /; s/  */ /g'
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/70$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "70$x did not build"; continue; }
    frames=$([[ $x == a ]] && echo 3 || echo 2)
    echo "==== 70$x --headless_surface --frames $frames"
    flock /tmp/work-0/app.lock "$d/Build/app" --headless_surface --frames $frames --output_folder "$d/out" \
        --output_image "$d/out/capture.png" > "$d/run.log" 2>&1
    echo "exit code $?"
    grep -E "runs on|queue famil|the timeline ends" "$d/run.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    echo "validation errors and hazards: $(grep -c -E 'ERROR' "$d/run.log")"
    (cd "$C" && ./shadertool.sh --check-image "$d/out/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
done
