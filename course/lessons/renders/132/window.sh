#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Lesson 132's two apps on the window path, without a window: --headless_surface makes the surface and the swapchain
# (B8G8R8A8_UNORM here): App A draws into it, and App B blits its picture onto it, converting the format.  bash window.sh > window.out 2>&1
set -u
source /opt/vulkan14/env.sh
WORK=SCRATCH; rm -rf "$WORK"; mkdir -p "$WORK"
for x in a b; do
    d=$WORK/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py ${MAINTAINERS}/lessons/132/answer/$x "$d" > /dev/null
    cp /home/you/gpud-course/Apps/132$x/expected.spec "$d/"
    echo "==== 132$x --headless_surface"
    flock SCRATCH bash /home/you/frgtools/refapp.sh "$d" --headless_surface 2>&1 | sed "s|$d/||g" | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    grep -h "runs on\|swapchain" "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//' | head -3
    echo "validation errors: $(grep -c 'Validation Error\|ERROR' "$d/Build/run.log")"
    rm -rf "$d/Build" "$d/Output"
done
