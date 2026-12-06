#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 62's measurement, in plain Vulkan: bash make.sh > make.out
# Needs the maintainer's files for its second half: lines 19 to 23 of make.out compile the reference apps' shaders
# (MAINTAINERS/reference_apps/lesson58 and lesson62), which a learner's course does not have. The first half needs
# only Vulkan and shaderc.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure62.cpp" -o "$B/m62" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log"; exit 1; }
"$B/m62" 2>&1 | grep -v 'Loader Message'
# The two apps' shaders compiled as RunApps compiles them, for Vulkan 1.3: the SPIR-V version, and what each uses.
B=$(mktemp -d)
for n in 58 62; do
    glslangValidator -V --target-env vulkan1.3 "${MAINTAINERS}/reference_apps/lesson$n/shader.comp" -o "$B/s.spv" > /dev/null
    spirv-dis "$B/s.spv" > "$B/s.txt"
    printf 'Lesson %s shader.comp: SPIR-V %s; OpControlBarrier %s, OpGroupNonUniformIAdd %s\n' "$n" \
        "$(grep -m1 -o 'Version: [0-9.]*' "$B/s.txt" | cut -d' ' -f2)" "$(grep -c 'OpControlBarrier' "$B/s.txt")" "$(grep -c 'OpGroupNonUniformIAdd' "$B/s.txt")"
done
# Lesson 62's shader names one extension, GL_KHR_shader_subgroup_arithmetic: the extensions and capabilities it compiles to.
printf '  extensions:%s\n' "$(grep -o 'OpSourceExtension "[^"]*"' "$B/s.txt" | cut -d'"' -f2 | sed 's/^/ /' | tr -d '\n')"
printf '  capabilities:%s\n' "$(grep -o 'OpCapability [A-Za-z]*' "$B/s.txt" | cut -d' ' -f2 | sed 's/^/ /' | tr -d '\n')"
printf '  subgroupElect: OpGroupNonUniformElect %s\n' "$(grep -c 'OpGroupNonUniformElect' "$B/s.txt")"
rm -rf "$B"
