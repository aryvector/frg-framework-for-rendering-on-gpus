#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 121's measurements, in plain Vulkan: bash make.sh SHADERS > make.out 2> words.out
# (SHADERS: the folder of the app's four shaders, ${MAINTAINERS}/reference_apps/lesson121). The pictures shown on the page go to 121-*.png here.
# Needs the maintainer's reference app for its argument; a learner's course does not have it.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure121.cpp" -o "$B/m121" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m121" "$1" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, four times as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('right', 'opaqueray', 'swapped'):
    im = Image.frombytes('RGBA', (64, 64), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/121-' + n + '.png')" "$B" "$D"
# Which validation layer the loader finds here: the one the program asks for by name.
echo "validation layer: $(vulkaninfo --summary 2> /dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/  */ /g')"
rm -rf "$B"
