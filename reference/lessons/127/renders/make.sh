#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 127's measurements, in plain Vulkan: bash make.sh [FOLDER] > make.out 2> words.out
# FOLDER holds shader.comp, the inline shader it measures: part1/ by default (the shader of this lesson's earlier app,
# kept here so that nothing outside renders/ is needed). The pipeline's shaders, a reference to compare with, are in
# shaders/ here. The timings (three sets of eighteen runs), which differ from run to run, go to timing.out here; the
# pictures to 127-*.png. The last line printed names the validation layer the loader was given (VK_LAYER_PATH).
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure127.cpp" -o "$B/m127" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m127" "${1:-$D/part1}" "$B" "$D/shaders" "$D/timing.out" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The pictures, four times as large, nearest, for the page.
python3 -c "
from PIL import Image; import sys
for n in ('pipeline', 'inline', 'branch'):
    im = Image.frombytes('RGBA', (64, 64), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/127-' + n + '.png')" "$B" "$D"
rm -rf "$B"
python3 -c "
import json, os
m = json.load(open(os.path.join(os.environ['VK_LAYER_PATH'], 'VkLayer_khronos_validation.json')))['layer']
print('the validation layer of this run (VK_LAYER_PATH): %s %s' % (m['name'], m['api_version']))" 2> /dev/null \
    || echo "the validation layer of this run: the system's (VK_LAYER_PATH is not set)"
