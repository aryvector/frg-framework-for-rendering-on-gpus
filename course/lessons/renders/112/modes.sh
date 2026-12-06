#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh
# The execution modes and float decorations of App A's culling shader, compiled: bash modes.sh > modes.out
# (RoundingModeRTE or RTZ would fix the direction of rounding; NoContraction would forbid a fused multiply-add.)
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
glslangValidator -V "${MAINTAINERS}/lessons/112/answer/a/Source/Shaders/cull.comp" -o "$B/cull.spv" > /dev/null
spirv-dis "$B/cull.spv" > "$B/cull.dis"
echo "execution modes:"; grep OpExecutionMode "$B/cull.dis" | sed 's/^ */  /'
echo "RoundingMode: $(grep -c RoundingMode "$B/cull.dis" || true), NoContraction: $(grep -c NoContraction "$B/cull.dis" || true)"
echo "OpFMul: $(grep -c OpFMul "$B/cull.dis" || true), OpFAdd: $(grep -c OpFAdd "$B/cull.dis" || true), OpFOrdLessThan: $(grep -c OpFOrdLessThan "$B/cull.dis" || true)"
rm -rf "$B"
