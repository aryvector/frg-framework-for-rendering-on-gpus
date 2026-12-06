#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 102, Step 5: do the checks depend on where a fragment area starts? The specification does not say which pixels
# group into an area, and the emulation lays the areas from the target's corner. Here each finished reference app is
# built with the emulation's areas started 1 pixel to the right, 1 pixel down, and both, and run as RunApps does
# (frgtools/refapp.sh, the spec of Apps/102a or Apps/102b), on the course's GPU.
#   bash starts.sh > starts.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/starts102; rm -rf "$WORK"; mkdir -p "$WORK"
OLD='return (floor(gl_FragCoord.xy / size) + 0.5) \* size;'
for x in a b; do
    [[ $x == a ]] && shader=street.frag || shader=petal.frag
    for start in "1 0" "0 1" "1 1"; do
        set -- $start
        d=$WORK/$x-$1-$2; mkdir -p "$d"
        python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
        cp "$COURSE/Apps/102$x/expected.spec" "$d/"
        echo "==== 102$x, the areas started at pixel ($1, $2)"
        new="const vec2 start = vec2($1.0, $2.0); return (floor((gl_FragCoord.xy - start) / size) + 0.5) * size + start;"
        [[ $(grep -c "$OLD" "$d/Source/Shaders/$shader") == 1 ]] || { echo "the line to change was not found once"; continue; }
        sed -i "s|$OLD|$new|" "$d/Source/Shaders/$shader"
        grep -h "const vec2 start" "$d/Source/Shaders/$shader" | sed 's/^ */changed line: /'
        flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | sed "s|$d/||g" | grep -v '^$'
        echo "exit: ${PIPESTATUS[0]}"
    done
done
rm -rf "$WORK"
