#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 132's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# The shader is read from shaders/ here: seams.comp, the measurement shader, with the modes the cases set.
# The pictures shown on the page go to 132-*.png here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure132.cpp" -o "$B/m132" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m132" "$D/shaders" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('exact', 'reference', 'right', 'offset', 'flat', 'big'):
    im = Image.frombytes('RGBA', (128, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/132-' + n + '.png')" "$B" "$D"
rm -rf "$B"
