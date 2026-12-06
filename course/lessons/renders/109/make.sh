#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 109's measurements, in plain Vulkan, run with each of two layers:
#   bash make.sh > make357.out 2> words357.out                  the layer the loader finds: the course's, 1.4.357
#                                       (Vulkan-ValidationLayers, tag vulkan-sdk-1.4.357.0, the Vulkan SDK 1.4.357's)
#   bash with275.sh bash make.sh > make.out 2> words.out        layer 1.3.275 (Ubuntu 24.04's, still installed)
# The file names are the ones the page and Test109LayerTools.cpp cite: make.out for 1.3.275, make357.out for 1.4.357.
# The first line of the words names the layer whose manifest was found; with275.sh adds, last, the library it opened.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
echo "the validation layer: $(vulkaninfo --summary 2>/dev/null | grep -o 'VK_LAYER_KHRONOS_validation .*' | head -1 | awk '{print $(NF-2)}')" >&2
g++ -std=c++20 -O1 "$D/measure109.cpp" -o "$B/m109" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m109" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
