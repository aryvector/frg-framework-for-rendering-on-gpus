#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 141's measurements, in plain Vulkan: bash make.sh COURSE [SHADERS] > make.out 2> words.out
# (COURSE: the course folder, for the engine's headers; SHADERS: the folder of Part 1's shader.comp, by default
# shaders/ beside this script.) The pictures shown on the page go to 141-*.png here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure141.cpp" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/134/answer/src/PathTracing/PathTracer.cpp")" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/55/answer/src/Pipelines/Compute.cpp")" \
    -o "$B/m141" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m141" "$1" "$B" "${2:-$D/shaders}" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('given', 'twice'):
    im = Image.frombytes('RGBA', (384, 256), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((768, 512), Image.NEAREST).save(sys.argv[2] + '/141-' + n + '.png')" "$B" "$D"
rm -rf "$B"
