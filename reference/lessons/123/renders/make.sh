#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 123's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# STOP=1 bash make.sh > make_stop.out 2> /dev/null: the same, the messenger answering VK_TRUE as the course's tests do.
# FULL=1 bash make.sh > /dev/null 2> full.out: the layer's whole messages as well.
# The five shaders are read from shaders/ here. The pictures shown on the page go to 123-*.png here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure123.cpp" -o "$B/m123" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m123" "$D/shaders" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, four times as large, nearest, for the page (not under STOP=1 or FULL=1).
[ -n "${STOP:-}${FULL:-}" ] || python3 -c "
from PIL import Image; import sys
for n in ('right', 'zero', 'twice'):
    im = Image.frombytes('RGBA', (64, 64), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/123-' + n + '.png')" "$B" "$D"
rm -rf "$B"
