#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh
# Lesson 85, Step 4, case 12: what the course's GPU says of multiDrawIndirect and of the limit that goes with it.
#   bash limits.sh > limits.out 2>&1
vulkaninfo 2>/dev/null | grep -m1 -E "deviceName"  | sed 's/^[[:space:]]*//'
vulkaninfo 2>/dev/null | grep -m1 -E "^[[:space:]]*multiDrawIndirect " | sed 's/^[[:space:]]*//'
vulkaninfo 2>/dev/null | grep -m1 -E "maxDrawIndirectCount" | sed 's/^[[:space:]]*//'
