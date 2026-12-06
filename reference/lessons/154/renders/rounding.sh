#!/usr/bin/env bash
[ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # glslangValidator and spirv-dis of the 1.4.357 SDK on the maintainer machine; elsewhere your own SDK
# Lesson 154, App B: which execution modes the finished task shader declares, and the float operations of its test.
# A shader's multiplies and adds round to the nearest float only if it declares RoundingModeRTE; this lists what
# gbuffer.task declares.   bash rounding.sh > rounding.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$W/b" > /dev/null
glslangValidator --target-env vulkan1.3 -S task -o "$W/task.spv" "$W/b/Source/Shaders/gbuffer.task" > "$W/log" 2>&1 || { echo "gbuffer.task: FAILED"; cat "$W/log"; exit 1; }
spirv-dis "$W/task.spv" > "$W/task.dis"
echo "gbuffer.task, compiled by glslangValidator (Vulkan 1.3 target): its execution modes"
grep -E "OpExecutionMode" "$W/task.dis" | sed 's/^ *//; s/^/    /'
echo "RoundingModeRTE: $(grep -c RoundingModeRTE "$W/task.dis"); RoundingModeRTZ: $(grep -c RoundingModeRTZ "$W/task.dis"); NoContraction: $(grep -c NoContraction "$W/task.dis")"
echo "float operations in the whole shader: OpFMul $(grep -c 'OpFMul' "$W/task.dis"), OpFAdd $(grep -c 'OpFAdd' "$W/task.dis"), OpFNegate $(grep -c 'OpFNegate' "$W/task.dis"), OpFOrdLessThan $(grep -c 'OpFOrdLessThan' "$W/task.dis")"
rm -rf "$W"
