#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 77: what the machine that ran this page's measurements is: its cores, and the line its caches move.
# bash machine.sh > machine.out
echo "cores: $(nproc)"
echo "the first-level data cache's line: $(getconf LEVEL1_DCACHE_LINESIZE) bytes"
grep -m1 'model name' /proc/cpuinfo | sed 's/^model name\s*: /processor: /'
