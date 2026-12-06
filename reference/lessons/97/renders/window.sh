#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 97's two finished apps on the window path, without a display: --headless_surface (VK_EXT_headless_surface)
# makes the framework use a surface, a swapchain and its images as the targets, as --window does, and present them.
# Each capture is then checked against the app's expected.spec.  bash window.sh > window.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/window97; rm -rf "$W"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/97$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "97$x did not build"; continue; }
    echo "==== 97$x --headless_surface"
    flock /tmp/work-0/app.lock "$d/Build/app" --headless_surface --output_folder "$d/out" \
        --output_image "$d/out/capture.png" > "$d/run.log" 2>&1
    echo "exit code $?"
    grep -E "Instance created|runs on" "$d/run.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/  *[A-Za-z]*\.cpp:[0-9]*$//'
    echo "lines of ERROR or of a hazard in the log: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$d/run.log")"
    (cd "$C" && ./shadertool.sh --check-image "$d/out/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
    if [[ $x == b ]]; then
        # What Step 19 says of --directions: the same measurement with 100 directions.
        echo "==== 97b --directions 100"
        flock /tmp/work-0/app.lock "$d/Build/app" --directions 100 --output_folder "$d/out100" > "$d/run100.log" 2>&1
        echo "exit code $?"
        grep "Copper .* worst " "$d/run100.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    fi
    rm -rf "$d/Build"
done
# The validation layer and the GPU of these runs, and the two facts of the GPU that Step 19 names.
echo "==== the layer and the GPU"
vulkaninfo --summary 2>/dev/null | grep -E 'VK_LAYER_KHRONOS_validation|apiVersion|deviceName' | sed 's/^[[:space:]]*//; s/  */ /g'
vulkaninfo 2>/dev/null | grep -E -A2 'standardSampleLocations|sampledImageIntegerSampleCounts|framebufferIntegerColorSampleCounts' \
    | grep -E 'standardSampleLocations|IntegerSampleCounts|IntegerColorSampleCounts|SAMPLE_COUNT' | sed 's/^[[:space:]]*//; s/  */ /g'
