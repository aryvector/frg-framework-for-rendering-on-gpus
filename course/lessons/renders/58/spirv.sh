#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 58's apps' compute shaders, compiled as the framework compiles them (shaderc for Vulkan 1.3, Lesson 21,
# Step 9; here glslangValidator with the same target): the SPIR-V version, and the instructions the page names.
#   bash spirv.sh > spirv.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
for f in a/Source/Shaders/brightest.comp a/Source/Shaders/sky.comp b/Source/Shaders/ribbons.comp; do
    python3 /home/you/frgtools/unmark.py "${MAINTAINERS}/lessons/58/answer/${f%%/*}" "$B/${f%%/*}" > /dev/null
    glslangValidator -V --target-env vulkan1.3 "$B/$f" -o "$B/s.spv" > /dev/null
    spirv-dis "$B/s.spv" > "$B/s.txt"
    printf '%s: SPIR-V %s; OpControlBarrier %s, OpAtomicUMax %s, OpGroupNonUniformIAdd %s, OpGroupNonUniformElect %s\n' \
        "$(basename "$f")" "$(grep -m1 -o 'Version: [0-9.]*' "$B/s.txt" | cut -d' ' -f2)" \
        "$(grep -c 'OpControlBarrier' "$B/s.txt")" "$(grep -c 'OpAtomicUMax' "$B/s.txt")" \
        "$(grep -c 'OpGroupNonUniformIAdd' "$B/s.txt")" "$(grep -c 'OpGroupNonUniformElect' "$B/s.txt")"
done
rm -rf "$B"
