#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 130's Part 1 measurements, in plain Vulkan: bash make.sh [FOLDER] > make.out 2> words.out
# FOLDER holds the shader.comp it measures: part1/ beside this file by default (Part 1's ray-query shader). The
# pictures shown on the page go to 130-*.png here.
set -euo pipefail
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure130.cpp" -o "$B/m130" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m130" "${1:-$D/part1}" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('right', 'wrong', 'surface', 'flat'):
    im = Image.frombytes('RGBA', (128, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/130-' + n + '.png')" "$B" "$D"
rm -rf "$B"
