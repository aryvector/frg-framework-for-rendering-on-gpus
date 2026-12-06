#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 150's measurements, in plain Vulkan: bash make.sh COURSE > make.out 2> words.out
# (COURSE: the course folder, for the engine's PathTracer.hpp and ReservoirValidation.hpp; EstimateBias is Lesson 149's
# answer.) The shader is read from shaders/ here: shader.comp, Part 1's shader (the old single app's). The pictures shown
# on the page go to 150-*.png here.
# Needs the maintainer's files (Lessons 134, 55 and 149's answers); a learner's course does not have them.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure150.cpp" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/134/answer/src/PathTracing/PathTracer.cpp")" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/55/answer/src/Pipelines/Compute.cpp")" \
    "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/149/answer/src/PathTracing/ReservoirValidation.cpp")" -o "$B/m150" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m150" "$D/shaders" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('given', 'nojacobian'):
    im = Image.frombytes('RGBA', (256, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((512, 256), Image.NEAREST).save(sys.argv[2] + '/150-' + n + '.png')" "$B" "$D"
rm -rf "$B"
