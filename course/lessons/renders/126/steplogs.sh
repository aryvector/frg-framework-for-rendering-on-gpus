#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# App B as it stands after Step 19 (every texel lit) and after Step 20 (the ray towards the lamp), each run as RunApps
# runs it (frgtools/refapp.sh, the reference framework), with what the app logged. The page's @seen of Steps 19 and 20
# quote the count.  bash steplogs.sh > steplogs.out 2>&1
set -u
WORK=SCRATCH; rm -rf "$WORK"; mkdir -p "$WORK"
for k in 19 20; do
    d=$WORK/b$k; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py ${MAINTAINERS}/lessons/126/answer/b "$d" $k > /dev/null
    cp /home/you/gpud-course/Apps/126b/expected.spec "$d/"
    echo "==== 126b as after Step $k"
    flock SCRATCH bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E 'passing|^\[' 
    grep -h "INFO  *Beacon  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    rm -rf "$d/Build" "$d/Output"
done
