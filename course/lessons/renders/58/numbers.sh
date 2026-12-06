#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 58's numbers the page and the specs quote (numbers.cpp says which): bash numbers.sh > numbers.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I /home/you/gpud-course/frg/include "$D/numbers.cpp" -o "$B/numbers"
"$B/numbers"
rm -rf "$B"
