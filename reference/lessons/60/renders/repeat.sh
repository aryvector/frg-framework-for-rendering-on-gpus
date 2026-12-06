#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 60's run-to-run measurement: Step 1's one-pool race five more times, each in a new process.
#   bash repeat.sh > repeat.out
# What it prints is what stays the same from run to run (the counts themselves do not): see Repeat() in measure60.cpp.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure60.cpp" -o "$B/m60" -lvulkan -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m60" repeat 2> /dev/null | grep -v 'Loader Message'
rm -rf "$B"
