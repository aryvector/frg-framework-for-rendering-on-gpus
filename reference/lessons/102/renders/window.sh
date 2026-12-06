#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 102's two finished apps on the window path, without a display: --headless_surface (VK_EXT_headless_surface)
# makes the framework use a surface, a swapchain and its images as the targets, as --window does, and present them.
# Each capture is then checked against the app's expected.spec. The rates are emulated: the course's GPU has no
# VK_KHR_fragment_shading_rate.  bash window.sh > window.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/window102; rm -rf "$W"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/102$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "102$x did not build"; continue; }
    echo "==== 102$x --headless_surface"
    # VK_LOADER_DEBUG=layer makes the loader say which layers it puts under the app: the framework asks for the
    # validation layer as optional and would run without it in silence.
    VK_LOADER_DEBUG=layer flock /tmp/work-0/app.lock "$d/Build/app" --headless_surface --output_folder "$d/out" \
        --output_image "$d/out/capture.png" > "$d/run.log" 2>&1
    echo "exit code $?"
    grep -E "runs on| rates: (applied|emulated)" "$d/run.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/  [A-Za-z]*\.cpp:[0-9]*$//'
    echo "the loader put the validation layer under the app: $(grep -q 'Insert instance layer "VK_LAYER_KHRONOS_validation"' "$d/run.log" && echo yes || echo no) (the layer it finds: $(vulkaninfo --summary 2>/dev/null | sed -n 's/^VK_LAYER_KHRONOS_validation *Khronos Validation Layer *\([0-9.]*\).*/\1/p'))"
    echo "lines of ERROR or of a hazard in the log: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$d/run.log")"
    (cd "$C" && ./shadertool.sh --check-image "$d/out/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
done
rm -rf "$W"
