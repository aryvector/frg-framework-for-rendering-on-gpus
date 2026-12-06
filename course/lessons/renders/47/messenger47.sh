#!/usr/bin/env bash
# Lesson 47, Step 7: messenger47.cpp, built and run against the Vulkan 1.4.357 SDK here (env.sh sourced explicitly).
#   bash messenger47.sh > messenger47.out
set -eu
cd "$(dirname "$0")"; [ -f /opt/vulkan14/env.sh ] && source /opt/vulkan14/env.sh; W=$(mktemp -d)
g++ -std=c++20 messenger47.cpp -o "$W/m" -lvulkan
echo "== VK_LAYER_PATH=$VK_LAYER_PATH"
"$W/m"
rm -rf "$W"
