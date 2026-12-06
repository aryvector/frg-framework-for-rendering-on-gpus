#!/usr/bin/env bash
# The course's GPU, llvmpipe, with its default vectors and with LP_NATIVE_VECTOR_WIDTH=128: its name and its subgroup
# size. bash subgroups.sh > subgroups.out
set -u
for W in default 128; do
    if [[ $W == default ]]; then V=$(vulkaninfo 2>/dev/null); else V=$(LP_NATIVE_VECTOR_WIDTH=$W vulkaninfo 2>/dev/null); fi
    echo "LP_NATIVE_VECTOR_WIDTH $W:"
    grep -m1 "deviceName" <<< "$V"
    grep -m1 "subgroupSize " <<< "$V"
done
