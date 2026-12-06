#!/usr/bin/env bash
# What a compute shader's three ways of reading the sky compile to (glslangValidator, then spirv-dis): textureLod at
# level 0, texture with no level, and texelFetch of one texel.  bash lod.sh > lod.out
set -eu
[ -f /opt/vulkan14/env.sh ] && source /opt/vulkan14/env.sh
B=$(mktemp -d)
for call in 'textureLod(sky, vec2(0.5), 0.0)' 'texture(sky, vec2(0.5))' 'texelFetch(sky, ivec2(64), 0)'; do
    cat > "$B/t.comp" <<GLSL
#version 450
layout(local_size_x = 1) in;
layout(set = 0, binding = 0) uniform sampler2D sky;
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D picture;
void main() { imageStore(picture, ivec2(0), $call); }
GLSL
    glslangValidator -V --target-env vulkan1.3 "$B/t.comp" -o "$B/t.spv" > /dev/null
    echo "$call:"
    spirv-dis "$B/t.spv" | grep -E "OpImageSample|OpImageFetch" | sed 's/^ *%[0-9]* = /  /'
done
rm -rf "$B"
