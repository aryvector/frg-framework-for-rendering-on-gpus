#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 74's two compiler probes (no GPU): bash probes.sh    writes ne.out and order.out beside itself
set -u
export LC_ALL=C
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); cd "$D"
{ g++ --version | head -1; g++ -std=c++20 -fsyntax-only ne.cpp 2>&1; echo "exit $?"; } > ne.out
{ g++ --version | head -1
  g++ -std=c++20 -O0 -fsanitize=undefined order.cpp -o "$B/order" 2>&1 && "$B/order" 2>&1; echo "exit $?"; } > order.out
rm -rf "$B"
