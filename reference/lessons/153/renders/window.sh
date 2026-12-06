#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 153, Step 18: both finished apps on the window path, --headless_surface (a surface, a swapchain and its images
# as the targets, presented each frame), as RunApps runs them otherwise.  bash window.sh > window.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
for x in a b; do
    d=/tmp/work-0/window153/$x; rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/153$x/expected.spec "$d/"
    echo "==== 153$x --headless_surface"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --headless_surface 2>&1 | sed "s|$d/||g" | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}; lines with ERROR in the log: $(grep -c ' ERROR ' "$d/Build/run.log")"
    grep -h -E 'swapchain|Swapchain' "$d/Build/run.log" | head -1 | sed 's/^[0-9:.]* *//' | cut -c1-150
done
rm -rf /tmp/work-0/window153
