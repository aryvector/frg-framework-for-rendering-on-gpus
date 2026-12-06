#!/usr/bin/env bash
# What the course's GPU reports that the two apps rely on: the subgroup size and operations, the invocations a group may
# have, and points bigger than 1.
#   bash limits.sh > limits.out
[ -f /opt/vulkan14/env.sh ] && source /opt/vulkan14/env.sh
vulkaninfo 2>/dev/null | grep -E "deviceName|maxComputeWorkGroupInvocations|^\s+subgroupSize |SUBGROUP_FEATURE_(BASIC|BALLOT)_BIT|largePoints|pointSizeGranularity" | sed 's/^\s*//' | sort -u
vulkaninfo 2>/dev/null | grep -A2 "pointSizeRange" | sed 's/^\s*//' | head -3
