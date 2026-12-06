#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# measure78.cpp with its messenger returning VK_TRUE, as the tests' messenger does (the layer then stops each call it
# reports), and vkCreateDevice's failure printed: bash stopping.sh > stopping.out 2> stopping.words
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
python3 - "$D/measure78.cpp" "$B/m78t.cpp" <<'PY'
import sys
t = open(sys.argv[1]).read()
for a, b in [('    }\n    return VK_FALSE;\n}', '    }\n    return VK_TRUE;\n}'),
             ('        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);',
              '        if (const VkResult r = vkCreateDevice(physical, &di, nullptr, &device); r != VK_SUCCESS)\n'
              '        {\n            std::printf("    vkCreateDevice: %d, no device\\n", int(r));\n'
              '            std::fflush(stdout);\n            std::exit(1);\n        }')]:
    assert t.count(a) == 1, a
    t = t.replace(a, b)
open(sys.argv[2], 'w').write(t)
PY
g++ -std=c++20 -O1 "$B/m78t.cpp" -o "$B/m78" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m78" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
