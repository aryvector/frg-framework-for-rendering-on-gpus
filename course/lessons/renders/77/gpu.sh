#!/usr/bin/env bash
# Lesson 77: what the two apps need of the GPU, as the course's GPU reports it (vulkaninfo).  bash gpu.sh > gpu.out
source /opt/vulkan14/env.sh
vulkaninfo 2>/dev/null > SCRATCH
grep -m1 -E "^\s*deviceName " SCRATCH | sed 's/^\s*//; s/\s\+=\s\+/ = /'
for k in textureCompressionBC maxComputeSharedMemorySize; do
    grep -m1 -E "^\s*$k " SCRATCH | sed 's/^\s*//; s/\s\+=\s\+/ = /'
done
grep -m1 -A3 -E "^\s*maxComputeWorkGroupCount" SCRATCH | tr -s ' \t\n' ' ' | sed 's/^ //; s/ $//'; echo
grep -m1 -E "^\s*maxComputeWorkGroupInvocations " SCRATCH | sed 's/^\s*//; s/\s\+=\s\+/ = /'
grep -m1 -A3 -E "^\s*maxComputeWorkGroupSize" SCRATCH | tr -s ' \t\n' ' ' | sed 's/^ //; s/ $//'; echo
rm -f SCRATCH
