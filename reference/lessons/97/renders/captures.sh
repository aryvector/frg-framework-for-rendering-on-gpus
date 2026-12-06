#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 97: five of appvariants.sh's changed apps run again with their captures kept, and each capture compared with
# the reference app's picture, pixel for pixel (captures.py). A maintainer's script, like appvariants.sh.
#   bash captures.sh > captures.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
NAMES="a20-full-size-targets a22-no-depth-barrier a23-no-hand-over a24-linear-sampler b21-no-det b23-no-gram-schmidt b26-no-hand-over"
# shellcheck disable=SC2086
bash "$HERE/appvariants.sh" $NAMES 2>&1 | grep -E '^====|^Mistake|^\[[0-9]/5\]|passing|^exit:|exit code'
echo "==== the captures"
# shellcheck disable=SC2086
python3 "$HERE/captures.py" /tmp/work-0/appvariants97 $NAMES
vulkaninfo --summary 2>/dev/null | grep -E 'VK_LAYER_KHRONOS_validation|apiVersion|deviceName' | sed 's/^[[:space:]]*//; s/  */ /g'
