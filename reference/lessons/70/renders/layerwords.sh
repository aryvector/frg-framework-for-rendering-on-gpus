#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# The validation layer's whole first message in two of Lesson 70's variant runs, a08 and b33: appvariants.out keeps
# only the first line of each message. Builds and runs the two variants with appvariants.sh, then prints, from each
# run's log, the first message with the lines that continue it.
#   bash layerwords.sh > layerwords.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/^/the layer found: /; s/  */ /g'
NAMES="a08-no-timeline-feature b33-canvas-never-cleared"
ONLY="$NAMES" bash "$HERE/appvariants.sh" > /dev/null 2>&1
for name in $NAMES; do
    echo "==== $name"
    awk '/ERROR +Validation/ { if (seen) exit; seen = 1; print; next } seen && /^ / { print; next } seen { exit }' \
        /tmp/work-0/appvariants70/$name/Build/run.log | sed 's/^[0-9:.]* *//; s/  *$//'
done
rm -rf /tmp/work-0/appvariants70   # this lesson's own working folder
