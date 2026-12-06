#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 56, App B's mistake b07 (both views of layer 0: each dispatch reads the layer it writes) run three more times,
# as appvariants.sh runs it, to see whether the race gives the same result each time.  bash race.sh > race.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/race56; rm -rf "$W"
echo "validation layer: $(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["layer"]["api_version"])' "$VK_LAYER_PATH/VkLayer_khronos_validation.json"), from $VK_LAYER_PATH"
for i in 1 2 3; do
    d=$W/b07-$i; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
    cp "$C/Apps/56b/expected.spec" "$d/"
    (cd "$d" && patch -s -p1 < "$HERE/variants/b07-both-views-layer-0.patch")
    echo "==== b07, run $i"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E "passing|FAILED"
    grep -h "cells differ" "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//'
done
rm -rf "$W"
