#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 62's two finished apps on the window path, without a display: --headless_surface (VK_EXT_headless_surface)
# makes the framework use a surface, a swapchain and its images as the targets, as --window does, and present them.
# Each capture is then checked against the app's expected.spec.  bash window.sh > window.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/window62; rm -rf "$W"
# The validation layer the runs find: its manifest's version (FRG loads the layer only if it is there).
echo "validation layer found: $(grep -o '"api_version": "[0-9.]*"' "${VK_LAYER_PATH%%:*}/VkLayer_khronos_validation.json" 2>/dev/null || echo none)"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/62$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "62$x did not build"; continue; }
    frames=$([[ $x == b ]] && echo 2 || echo 1)
    echo "==== 62$x --headless_surface --frames $frames"
    flock /tmp/work-0/app.lock "$d/Build/app" --headless_surface --frames $frames --output_folder "$d/out" \
        --output_image "$d/out/capture.png" > "$d/run.log" 2>&1
    echo "exit code $?"
    grep -E "Instance created|runs on|Swapchain created|lanes, between|samples a pixel" "$d/run.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/  *[A-Za-z]*\.cpp:[0-9]*$//'
    # FRG logs each message of the layer as "ERROR    Validation ..." (a hazard too, under layer 1.4.357).
    echo "validation errors and hazards: $(grep -c -E 'ERROR +Validation' "$d/run.log")"
    (cd "$C" && ./shadertool.sh --check-image "$d/out/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
done
