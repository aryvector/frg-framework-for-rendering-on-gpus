#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 102's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# (previous_frame.png is the copy beside this script; the old app's folder, apps/lesson102, held it before)
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
python3 -c "
from PIL import Image; import sys
open(sys.argv[2], 'wb').write(Image.open(sys.argv[1]).convert('RGBA').tobytes())" "$D/previous_frame.png" "$B/frame.rgba"
g++ -std=c++20 -O1 "$D/measure102.cpp" -o "$B/m102" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m102" "$B/frame.rgba" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
