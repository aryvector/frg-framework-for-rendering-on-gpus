#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# What the course's GPU allows an R32_UINT image of optimal tiling, from vulkaninfo: bash r32ui.sh > r32ui.out
# The list has no FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT, which a linear sampler needs (VUID-vkCmdDraw-magFilter-04553).
vulkaninfo --show-formats 2>/dev/null | python3 -c '
import sys
lines = sys.stdin.read().splitlines()
k = lines.index("\tFORMAT_R32_UINT")            # in its group of formats
j = next(i for i in range(k, len(lines)) if lines[i].strip().startswith("optimalTilingFeatures"))
print("FORMAT_R32_UINT, optimal tiling:")
for line in lines[j + 1:]:
    if not line.startswith("\t\t"): break
    print("  " + line.strip())
'
