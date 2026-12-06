#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# What the page says of the machine it was measured on: bash limits.sh > limits.out
# The loader, the validation layer, the GPU and its standardSampleLocations limit, as vulkaninfo reports them.
set -eu
vulkaninfo 2> /dev/null | grep -m 4 -E 'Vulkan Instance Version|VK_LAYER_KHRONOS_validation|apiVersion|deviceName'
vulkaninfo 2> /dev/null | grep -m 1 standardSampleLocations
