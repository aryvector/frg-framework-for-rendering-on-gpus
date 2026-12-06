#!/usr/bin/env bash
# Lesson 77: what the two apps need of the GPU, as the course's GPU reports it (vulkaninfo).  bash gpu.sh > gpu.out
source /opt/vulkan14/env.sh
vulkaninfo 2>/dev/null > /tmp/work-0/gpu77.txt
grep -m1 -E "^\s*deviceName " /tmp/work-0/gpu77.txt | sed 's/^\s*//; s/\s\+=\s\+/ = /'
for k in textureCompressionBC maxComputeSharedMemorySize; do
    grep -m1 -E "^\s*$k " /tmp/work-0/gpu77.txt | sed 's/^\s*//; s/\s\+=\s\+/ = /'
done
grep -m1 -A3 -E "^\s*maxComputeWorkGroupCount" /tmp/work-0/gpu77.txt | tr -s ' \t\n' ' ' | sed 's/^ //; s/ $//'; echo
grep -m1 -E "^\s*maxComputeWorkGroupInvocations " /tmp/work-0/gpu77.txt | sed 's/^\s*//; s/\s\+=\s\+/ = /'
grep -m1 -A3 -E "^\s*maxComputeWorkGroupSize" /tmp/work-0/gpu77.txt | tr -s ' \t\n' ' ' | sed 's/^ //; s/ $//'; echo
rm -f /tmp/work-0/gpu77.txt
