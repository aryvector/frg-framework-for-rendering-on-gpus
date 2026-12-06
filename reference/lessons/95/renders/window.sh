#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 95's two finished apps on the window path, without a display: --headless_surface (VK_EXT_headless_surface)
# makes the framework use a surface, a swapchain and its images as the targets, as --window does, and present them.
# Each capture is then checked against the app's expected.spec.  bash window.sh > window.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/window95; rm -rf "$W"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/95$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "95$x did not build"; continue; }
    ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
    echo "==== 95$x --headless_surface $ARGS"
    # shellcheck disable=SC2086
    VK_LOADER_DEBUG=layer flock /tmp/work-0/app.lock "$d/Build/app" --headless_surface --output_folder "$d/out" \
        --output_image "$d/out/capture.png" $ARGS > "$d/run.log" 2>&1
    echo "exit code $?"
    grep -E "runs on" "$d/run.log" | sed 's/^[0-9:.]* *INFO *[A-Za-z]* *//; s/  [A-Za-z]*\.cpp:[0-9]*$//'
    # The loader's own line (VK_LOADER_DEBUG=layer) shows the validation layer was loaded, and from where.
    grep -m1 -o "Insert instance layer.*" "$d/run.log"
    echo "lines of ERROR or of a hazard in the log: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$d/run.log")"
    (cd "$C" && ./shadertool.sh --check-image "$d/out/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
    if [[ $x == b ]]; then
        # What Step 21 says of the options: another pixel picked, a die's.
        echo "==== 95b --frames 2 --pick_x 100 --pick_y 120"
        flock /tmp/work-0/app.lock "$d/Build/app" --frames 2 --pick_x 100 --pick_y 120 --output_folder "$d/out2" > "$d/run2.log" 2>&1
        echo "exit code $?"
        grep "Picker .* frame [0-9]*: pixel" "$d/run2.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
        echo "==== 95b --pick_x 600"
        flock /tmp/work-0/app.lock "$d/Build/app" --pick_x 600 --output_folder "$d/out3" > "$d/run3.log" 2>&1
        echo "exit code $?"
        grep -m1 "outside the" "$d/run3.log" | sed 's/^[0-9:.]* *ERROR *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//; s/  *(refimpl.cpp:[0-9]*)//'
    fi
    rm -rf "$d/Build"
done
