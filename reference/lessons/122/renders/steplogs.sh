#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# What App B logs as it stands after Steps 18 and 19 (the page's "Logged" lines of those steps), run as RunApps runs it.
#   bash steplogs.sh > steplogs.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/steplogs122; rm -rf "$WORK"; mkdir -p "$WORK"
for k in 18 19; do
    d=$WORK/b$k; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" $k > /dev/null
    cp /home/you/gpud-course/Apps/122b/expected.spec "$d/"
    echo "==== App B after Step $k"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep 'passing\.'
    grep -h "INFO  *Terrain  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
done
rm -rf "$WORK"
