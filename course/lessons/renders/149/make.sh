#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 149's measurements, in plain Vulkan: bash make.sh COURSE > make.out 2> words.out
# (COURSE: the course folder, for the engine's headers: PathTracer.hpp, Reservoir.hpp and ReservoirValidation.hpp.) The
# shader is read from shaders/ here; the engine's ValidateReservoirs, EstimateBias and RendersToDetect are this lesson's
# answer. The pictures shown on the page go to 149-*.png here.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure149.cpp" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/134/answer/src/PathTracing/PathTracer.cpp")" "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/55/answer/src/Pipelines/Compute.cpp")" \
    "$(bash ${MAINTAINERS}/tools/answer_tree.sh "$1" "$B" "${MAINTAINERS}/lessons/149/answer/src/PathTracing/ReservoirValidation.cpp")" -o "$B/m149" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m149" "$D/shaders" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, seed 1 as given and with the NaN, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('given', 'nan'):
    im = Image.frombytes('RGBA', (256, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((512, 256), Image.NEAREST).save(sys.argv[2] + '/149-' + n + '.png')" "$B" "$D"
rm -rf "$B"
