#!/usr/bin/env bash
# Lesson 150's measurements, in plain Vulkan: bash make.sh COURSE SHADERS > make.out 2> words.out
# (COURSE: the course folder, for the engine's PathTracer.hpp and ReservoirValidation.hpp; SHADERS: the folder of the
# app's shader.comp, /tmp/bundle/reference_apps/lesson150; EstimateBias is Lesson 149's answer.) The pictures shown on
# the page go to 150-*.png here.
# Needs the maintainer's files (the reference app, and Lessons 134, 55 and 149's answers); a learner's course does not
# have them.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure150.cpp" "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../../134/answer/src/PathTracing/PathTracer.cpp")" "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../../55/answer/src/Pipelines/Compute.cpp")" \
    "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../../149/answer/src/PathTracing/ReservoirValidation.cpp")" -o "$B/m150" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m150" "$2" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, twice as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('given', 'nojacobian'):
    im = Image.frombytes('RGBA', (256, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((512, 256), Image.NEAREST).save(sys.argv[2] + '/150-' + n + '.png')" "$B" "$D"
rm -rf "$B"
