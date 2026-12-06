#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 125's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# The program's three shaders are in shaders/ beside this script (another folder may be given as the argument).
# The pictures shown on the page go to 125-*.png here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure125.cpp" -o "$B/m125" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m125" "${1:-$D/shaders}" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('right', 'noconfirm', 'opaque', 'once', 'tmax'):
    im = Image.frombytes('RGBA', (128, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/125-' + n + '.png')" "$B" "$D"
rm -rf "$B"
