#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 89, Step 7's last rule: the features structure with its sType left 0: bash stype.sh > stype.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/stype.cpp" -o "$B/stype" -lvulkan
"$B/stype" 2> /dev/null | grep -v 'Loader Message'
rm -rf "$B"
