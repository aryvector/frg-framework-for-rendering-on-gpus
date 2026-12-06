#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 115: which Vulkan functions this machine's loader exports by name, for the five the app loads with
# vkGetDeviceProcAddr, and the two more Lesson 116 loads. bash loader.sh > loader.out
set -eu
SYSTEM=$(ldconfig -p | grep 'libvulkan.so.1 ' | head -1 | awk '{print $NF}')
# Two loaders: the system's, and the one the course's apps and tests run with here (env.sh puts /opt/vulkan14/lib first).
for L in "$SYSTEM" "$(readlink -f /opt/vulkan14/lib/libvulkan.so.1)"; do
    echo "the loader: $L, $(nm -D "$L" | grep -c ' T vk') functions exported by name"
    for f in vkGetDeviceProcAddr vkGetAccelerationStructureBuildSizesKHR vkCreateAccelerationStructureKHR vkDestroyAccelerationStructureKHR \
             vkCmdBuildAccelerationStructuresKHR vkGetAccelerationStructureDeviceAddressKHR \
             vkCmdWriteAccelerationStructuresPropertiesKHR vkCmdCopyAccelerationStructureKHR; do
        if nm -D "$L" | grep -q " T $f\$"; then echo "  $f: exported"; else echo "  $f: not exported"; fi
    done
done
