#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# make.sh five times over: the two lines of case 4 (culled objects counted) from each run, where two invocations write
# slots 24 to 31 and the order of their writes is not defined. bash again.sh > again.out
set -eu
D=$(cd "$(dirname "$0")" && pwd)
for run in 1 2 3 4 5; do
    echo "run $run:"
    bash "$D/make.sh" 2> /dev/null | sed -n 17,18p
done
