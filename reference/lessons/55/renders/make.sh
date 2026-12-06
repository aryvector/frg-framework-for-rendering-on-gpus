#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 55's measurements, in plain Vulkan: bash make.sh > make.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure55.cpp" -o "$B/m55" -lvulkan -lshaderc 2> "$B/build.log" || { cat "$B/build.log"; exit 1; }
"$B/m55" 2>&1 | grep -v 'Loader Message'
rm -rf "$B"
# The same workgroup size from specialization constants, compiled for Vulkan 1.2 and for 1.3: how its size is declared.
B=$(mktemp -d)
for t in vulkan1.2 vulkan1.3; do
    glslangValidator -V --target-env $t "$D/sized.comp" -o "$B/s.spv" > /dev/null
    echo "sized.comp, --target-env $t:"; spirv-dis "$B/s.spv" | grep -E 'OpExecutionMode|BuiltIn WorkgroupSize' | sed 's/^ */  /'
done
rm -rf "$B"
