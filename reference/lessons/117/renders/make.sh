#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 117's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# The pictures shown on the page go to 117-*.png here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure117.cpp" -o "$B/m117" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m117" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, four times as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('right', 'opaque', 'first'):
    im = Image.frombytes('RGB', (64, 64), open(sys.argv[1] + '/' + n + '.rgb', 'rb').read())
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/117-' + n + '.png')" "$B" "$D"
rm -rf "$B"
