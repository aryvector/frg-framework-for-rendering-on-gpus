#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 53, Step 10: what bug 04 (the last value left out of the sum) needs of the seed. CPU only: the values and the
# bound, as the reference test makes them; bug 04's error taken as the last value / 256. seeds.sh > seeds.out
set -u
D=$(cd "$(dirname "$0")" && pwd)
B=$(mktemp -d)
g++ -std=c++17 -O1 "$D/seeds.cpp" -o "$B/seeds"
"$B/seeds"
rm -rf "$B"
