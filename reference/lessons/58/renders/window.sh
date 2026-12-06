#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 58's two finished apps on the window path, without a display: --headless_surface (VK_EXT_headless_surface)
# makes the framework use a surface, a swapchain and its images (B8G8R8A8_UNORM) as the targets, as --window does, and
# present them. Each capture is then checked against the app's expected.spec.  bash window.sh > window.out 2>&1
# (The model: Lesson 56's renders/window.sh.)
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/window58; rm -rf "$W"
echo "the validation layer: $(grep -m1 -o '"api_version": "[^"]*"' "${VK_LAYER_PATH:-/usr/share/vulkan/explicit_layer.d}/VkLayer_khronos_validation.json" 2>/dev/null || echo 'none found'), from ${VK_LAYER_PATH:-the system}"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/58$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "58$x did not build"; continue; }
    frames=$([[ $x == a ]] && echo 2 || echo 1)
    echo "==== 58$x --headless_surface --frames $frames"
    flock /tmp/work-0/app.lock "$d/Build/app" --headless_surface --frames $frames --output_folder "$d/out" \
        --output_image "$d/out/capture.png" > "$d/run.log" 2>&1
    echo "exit code $?"
    grep -E "runs on|brightest:|subgroups of" "$d/run.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/  [A-Za-z]*\.cpp:[0-9]*$//'
    echo "validation layer errors: $(grep -c 'ERROR    Validation' "$d/run.log")"
    (cd "$C" && ./shadertool.sh --check-image "$d/out/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
done
