#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 121, Step 11's rule: what glslang says of ignoreIntersectionEXT written as a call. bash glsl.sh > glsl.out
set -u
B=$(mktemp -d)
cat > "$B/paren.rahit" <<'GLSL'
#version 460
#extension GL_EXT_ray_tracing : require
hitAttributeEXT vec2 bary;
void main() { if (fract(bary.x * 4.0) < 0.5) ignoreIntersectionEXT(); }
GLSL
echo "glslangValidator -V --target-env vulkan1.2 paren.rahit"
(cd "$B" && glslangValidator -V --target-env vulkan1.2 paren.rahit -o paren.spv 2>&1 | sed '/^$/d'; echo "exit code ${PIPESTATUS[0]}")
rm -rf "$B"
