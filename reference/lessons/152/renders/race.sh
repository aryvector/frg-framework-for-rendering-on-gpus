#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 152, run b07 (no barrier() in App B's tile) three more times, as appvariants.sh runs it: a race's values
# change from run to run. bash race.sh > race.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
for k in 1 2 3; do
    echo "== b07, run $k"
    ONLY=b07-no-barrier-in-tile bash "$HERE/appvariants.sh" 2>&1 | grep -E "passing|^regions"
done
echo "race exit 0"
