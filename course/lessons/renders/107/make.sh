#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 107's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# card.txt, beside this script, holds the test card's numbers (App A's README has the same): they are written out as
# the 240 bytes of the buffer, which the program reads.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
python3 - "$D/card.txt" "$B/draws.bin" <<'PY'
import struct, sys
numbers = [int(word, 0) for line in open(sys.argv[1]) if not line.startswith('#') for word in line.split()]
open(sys.argv[2], 'wb').write(struct.pack(f'<{len(numbers)}I', *numbers))
PY
g++ -std=c++20 -O1 "$D/measure107.cpp" -o "$B/m107" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m107" "$B/draws.bin" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
