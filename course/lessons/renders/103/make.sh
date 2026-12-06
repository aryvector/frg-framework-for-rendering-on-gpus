#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 103's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# (triangles.bin is the copy beside this script, or is made from triangles.txt). Each picture goes to coverage.txt, for the figures.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure103.cpp" -o "$B/m103" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
T="$D/triangles.bin"
if [ ! -f "$T" ]; then   # a copy without triangles.bin: the same 72 bytes, made from triangles.txt
    T="$B/triangles.bin"
    python3 -c 'import struct, sys; v = [float(x) for l in open(sys.argv[1]) if not l.startswith("#") for x in l.split()]; open(sys.argv[2], "wb").write(struct.pack("<%df" % len(v), *v))' "$D/triangles.txt" "$T"
fi
"$B/m103" "$T" "$D/coverage.txt" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
