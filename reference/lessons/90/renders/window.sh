#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 90's two finished apps on the window path, without a display: --headless_surface (VK_EXT_headless_surface)
# makes the framework use a surface, a swapchain and its images as the targets, as --window does, and present them.
# Each capture is then checked against the app's expected.spec.  bash window.sh > window.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/window90; rm -rf "$W"
echo "the validation layer of these runs: $(vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | tr -s ' ')"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/90$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "90$x did not build"; continue; }
    frames=$([[ $x == a ]] && echo 1 || echo 11)
    echo "==== 90$x --headless_surface --frames $frames"
    flock /tmp/work-0/app.lock "$d/Build/app" --headless_surface --frames $frames --output_folder "$d/out" \
        --output_image "$d/out/capture.png" > "$d/run.log" 2>&1
    echo "exit code $?"
    grep -E "runs on" "$d/run.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/  [A-Za-z]*\.cpp:[0-9]*$//'
    grep -o 'Instance created: .*validation o[nf]*' "$d/run.log"
    echo "lines of ERROR or hazard in the log: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$d/run.log")"
    (cd "$C" && ./shadertool.sh --check-image "$d/out/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
done
rm -rf "$W"
