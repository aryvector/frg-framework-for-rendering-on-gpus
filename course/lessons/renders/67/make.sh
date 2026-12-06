#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 67's measurements, in plain Vulkan: bash make.sh > make.out 2> words.out
# make.out is what the page shows; words.out holds the layer's message for each error (for a VUID, once, the
# specification's words it quotes).
# make-1.3.275.sh runs it once more on layer 1.3.275: > make-1.3.275.out 2> words-1.3.275.out. Step 2 quotes its words.
# m67none.cpp, m67derived.cpp and m67rendering.cpp are this program with other cases (A to E, G, F), from the
# lesson's independent review, 21 November: each built as below and run the same way, > NAME.out 2> NAME.words; each
# .out starts with the layer the run loaded.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure67.cpp" -o "$B/m67" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m67" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
# The At work box: the device extension that lets dynamic rendering read the pixel's own value, as vulkaninfo lists it.
echo "12. vulkaninfo: the GPU, and its device extension for dynamic rendering's local read:"
vulkaninfo 2> /dev/null | grep -E "^\s*deviceName|VK_KHR_dynamic_rendering_local_read" | sed -E 's/\s+/ /g; s/^ /    /' | awk '!seen[$0]++'
rm -rf "$B"
