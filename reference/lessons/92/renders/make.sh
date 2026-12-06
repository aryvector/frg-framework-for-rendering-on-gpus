#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 92's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure92.cpp" -o "$B/m92" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
set -o pipefail
rc=0; "$B/m92" 2> "$B/words" | grep -v 'Loader Message' || rc=$?
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
# measure92 returns 1 when a case's process did not end with exit 0 (no validation layer found, for one)
[ "$rc" -eq 0 ] || { echo "make.sh: measure92 failed (exit $rc): a case measured nothing" >&2; exit "$rc"; }
