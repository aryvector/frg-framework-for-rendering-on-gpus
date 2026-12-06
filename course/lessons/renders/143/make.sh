#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 143's measurements, in plain Vulkan: bash make.sh COURSE [SHADERS] > make.out 2> words.out
# (COURSE: the course folder, no longer read, kept so the command is the other lessons'; SHADERS: the folder of Part 1's
# shader.comp, by default shaders/ beside this script.) The pictures shown on the page go to 143-*.png here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure143.cpp" -o "$B/m143" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m143" "$1" "$B" "${2:-$D/shaders}" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('given', 'ended'):
    im = Image.frombytes('RGBA', (256, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((512, 256), Image.NEAREST).save(sys.argv[2] + '/143-' + n + '.png')" "$B" "$D"
rm -rf "$B"
