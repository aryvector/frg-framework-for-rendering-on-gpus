#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 59's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# make.out is what the page shows; words.out holds the specification's words the layer quoted for each VUID.
# make_stop.out (written beside this script): the same cases with the messenger answering VK_TRUE, as the tests' does,
# so that the layer stops each call it reports.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure59.cpp" -o "$B/m59" -lvulkan -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m59" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
"$B/m59" stop 2> /dev/null | grep -v 'Loader Message' > "$D/make_stop.out"
rm -rf "$B"
