#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Builds and runs pool_flag.cpp (plain Vulkan, the course's GPU, the validation layer):  bash pool_flag.sh > pool_flag.out
set -eu
cd "$(dirname "$0")"; W=$(mktemp -d)
g++ -std=c++20 -O1 pool_flag.cpp -o "$W/p" -lvulkan
VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json timeout 120 "$W/p"
rm -rf "$W"
