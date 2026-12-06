#!/usr/bin/env bash
# What the course's GPU and validation layer offer for this lesson's two apps, from vulkaninfo:
#   bash features.sh > features.out
source /opt/vulkan14/env.sh
V=$(vulkaninfo 2>/dev/null)
echo "$V" | grep -m1 "deviceName" | sed 's/^\s*//; s/  */ /g'
echo "$V" | grep -m1 "apiVersion" | sed 's/^\s*//; s/  */ /g'
echo "$V" | grep -m1 -A1 "VK_LAYER_KHRONOS_validation" | head -1 | sed 's/^ *//'
for f in multiDrawIndirect drawIndirectFirstInstance drawIndirectCount maxDrawIndirectCount VK_EXT_multi_draw \
         maxMultiDrawCount multiDraw; do
    echo "$V" | grep -m1 -E "^\s*$f\b" | sed 's/^\s*//; s/  */ /g'
done
echo "$V" | grep -m1 -A2 "framebufferColorSampleCounts" | sed 's/^\s*//' | tr '\n' ' '; echo
echo "$V" | grep -m1 -A2 "framebufferDepthSampleCounts" | sed 's/^\s*//' | tr '\n' ' '; echo
# The memory types: a transient attachment saves memory only where one of them is lazily allocated.
echo "$V" | grep -m1 "memoryTypes: count" | sed 's/^\s*//'
echo "$V" | grep -A8 "memoryTypes: count" | grep -E "MEMORY_PROPERTY" | sed 's/^\s*//' | sort -u | tr '\n' ' '; echo
echo "memory types with MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT: $(echo "$V" | grep -c "MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT")"
