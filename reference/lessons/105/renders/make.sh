#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 105's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# (layers.bin, the measured frame, 128 bytes, is beside it;
# where it is missing, it is written from the bytes below). The frames shown on the page go to 105-*.png here.
# make-shaderc2026.out: the same run with libshaderc 2026.1 (glslang 16.1.0, Ubuntu's libshaderc1_2026.1-1) first on
# LD_LIBRARY_PATH, 24 November 2026: identical to make.out. Item 6's discard is OpDemoteToHelperInvocation there, which is
# why the device enables shaderDemoteToHelperInvocation (without it, the layer reports VUID-VkShaderModuleCreateInfo-pCode-08740).
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
[ -f "$D/layers.bin" ] || python3 -c "import sys; open(sys.argv[1], 'wb').write(bytes.fromhex(sys.argv[2]))" "$D/layers.bin" \
    0700000003000000000080bf000080bfcdcc4c3f0000803f000080bfcdcc4c3f000080bf0000803fcdcc4c3f0000803f0000803fcdcc4c3f666666bf666666bfcdcc4c3e6666663f9a9919bfcdcc4c3ecdcc4cbe3333733fcdcc4c3e040000000500000006000000000000000100000002000000010000000300000002000000
g++ -std=c++20 -O1 "$D/measure105.cpp" -o "$B/m105" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m105" "$D/layers.bin" "$B" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The frames, four times as large, nearest, for the page: 105-right.png and the rest.
python3 -c "
from PIL import Image; import sys
for n in ('right', 'count', 'noplane', 'darkened', 'discard'):
    im = Image.frombytes('RGBA', (64, 64), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/105-' + n + '.png')" "$B" "$D"
rm -rf "$B"
