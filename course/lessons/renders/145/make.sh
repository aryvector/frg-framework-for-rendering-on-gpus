#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 145's measurements, in plain Vulkan: bash make.sh COURSE > make.out 2> words.out
# (COURSE: the course folder, for the engine's Reservoir.hpp and Random.hpp.) The shader is read from shaders/ here; the
# picture shown on the page goes to 145-given.png here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -ffp-contract=off -I "$1/frg/include" "$D/measure145.cpp" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/145/answer/src/PathTracing/Reservoir.cpp")" \
    "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/139/answer/src/PathTracing/Random.cpp")" -o "$B/m145" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m145" "$D/shaders" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The picture, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
im = Image.frombytes('RGBA', (256, 128), open(sys.argv[1] + '/given.rgba', 'rb').read()).convert('RGB')
im.resize((512, 256), Image.NEAREST).save(sys.argv[2] + '/145-given.png')" "$B" "$D"
rm -rf "$B"
