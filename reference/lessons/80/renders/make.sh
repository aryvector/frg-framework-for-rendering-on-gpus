#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 80's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure80.cpp" -o "$B/m80" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
L0=$(cut -d' ' -f1-3 /proc/loadavg)
"$B/m80" 2> "$B/words" | grep -v 'Loader Message'
echo "the machine: $(nproc) cores; load average (1, 5, 15 minutes) before: $L0; after: $(cut -d' ' -f1-3 /proc/loadavg)"
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
