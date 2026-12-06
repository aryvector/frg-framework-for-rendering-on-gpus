#!/usr/bin/env bash
# Lesson 153, Steps 3 and 4: what the course's GPU offers, and the six reference shaders compiled for Vulkan 1.3 and
# checked with spirv-val (the maintainer's answers, which your course does not have).  bash make.sh > make.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
W=/tmp/work-0/make153; rm -rf "$W"; mkdir -p "$W"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$W/a" > /dev/null
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$W/b" > /dev/null
echo "== the course's GPU: its name, cooperative matrices, subgroups"
vulkaninfo 2>/dev/null | grep -E '^\s*deviceName' | head -1 | sed 's/^\s*//'
echo "VK_KHR_cooperative_matrix listed: $(vulkaninfo 2>/dev/null | grep -c 'VK_KHR_cooperative_matrix')"
vulkaninfo 2>/dev/null | grep -E '^\s*(subgroupSize|minSubgroupSize|maxSubgroupSize|computeFullSubgroups|shaderFloat16|storageBuffer16BitAccess|vulkanMemoryModel) ' | sed 's/^\s*//; s/  */ /g' | sort -u
echo "== the six shaders, glslangValidator --target-env vulkan1.3, then spirv-val"
for f in a/Source/Shaders/grade_coop.comp a/Source/Shaders/grade.comp a/Source/Shaders/show.comp \
         b/Source/Shaders/upscale_coop.comp b/Source/Shaders/upscale.comp b/Source/Shaders/show.comp; do
    out="$W/$(echo "$f" | tr '/' '_').spv"
    if glslangValidator -V --target-env vulkan1.3 "$W/$f" -o "$out" > "$W/log" 2>&1 && spirv-val --target-env vulkan1.3 "$out"; then
        echo "$f: compiled, valid; SPIR-V $(spirv-dis "$out" | sed -n 's/^; Version: //p' | head -1); capabilities $(spirv-dis "$out" | sed -n 's/^ *OpCapability //p' | tr '\n' ' ')"
    else
        echo "$f: FAILED"; cat "$W/log"
    fi
done
echo "== the cooperative-matrix instructions in the real paths' shaders"
for f in a_Source_Shaders_grade_coop.comp b_Source_Shaders_upscale_coop.comp; do
    echo "$f: $(spirv-dis "$W/$f.spv" | grep -oE 'OpCooperativeMatrix(Load|Store|MulAdd)KHR' | sort | uniq -c | tr -s ' ' | tr '\n' ';')"
done
rm -rf "$W"
