#!/usr/bin/env bash
# The course GPU's queue families, as vulkaninfo lists them: bash queues.sh > queues.out
vulkaninfo 2>/dev/null | grep -A12 "^VkQueueFamilyProperties"
