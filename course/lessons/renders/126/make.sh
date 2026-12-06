#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 126's Part 1 measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# The shader it measures is part1/shader.comp here (the arrow-over-a-floor shader of Steps 1 to 4; a folder holding
# another shader.comp can be given as the first argument). The pictures shown on the page go to 126-*.png here, the 56
# rotations to rotations.out, and the sweep of rotations to sweep.out.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
SHADER=${1:-$D/part1}
g++ -std=c++20 -O1 "$D/measure126.cpp" -o "$B/m126" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m126" "$SHADER" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The layer this ran with: one line after the measurements (the page shows lines 1 to 28).
python3 -c "
import json, sys
print('the validation layer:', json.load(open(sys.argv[1] + '/VkLayer_khronos_validation.json'))['layer']['api_version'], 'from', sys.argv[1])" "$VK_LAYER_PATH"
# The checks that read an estimate, over 56 rotations of the directions: to rotations.out here.
"$B/m126" "$SHADER" "$B" rotations 2> /dev/null | grep -v 'Loader Message' > "$D/rotations.out"
# The pixel near the arrow over every rotation at once: to sweep.out here.
"$B/m126" "$SHADER" "$B" sweep 2> /dev/null | grep -v 'Loader Message' > "$D/sweep.out"
# The pictures, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('right', 'four', 'tmin', 'fixed', 'radius'):
    im = Image.frombytes('RGBA', (128, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/126-' + n + '.png')" "$B" "$D"
rm -rf "$B"
