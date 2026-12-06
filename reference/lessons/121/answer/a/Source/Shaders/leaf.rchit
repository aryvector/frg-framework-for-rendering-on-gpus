//@@ step 12
#version 460
#extension GL_EXT_ray_tracing : require

layout(set = 0, binding = 2) uniform sampler2D leaf;
layout(set = 0, binding = 3, std430) readonly buffer Vertices { float vertices[]; };
layout(set = 0, binding = 4, std430) readonly buffer Indices { uint indices[]; };

layout(location = 0) rayPayloadInEXT vec3 colour;
hitAttributeEXT vec2 bary;

const float kTanHalf       = 0.40;
const float kTexelsPerUnit = 256.0;

vec2 CornerUv(uint corner)
{
    const uint at = indices[3u * uint(gl_PrimitiveID) + corner] * 8u;
    return vec2(vertices[at + 6u], vertices[at + 7u]);
}

void main()
{
    const vec2 uv = CornerUv(0u) * (1.0 - bary.x - bary.y) + CornerUv(1u) * bary.x + CornerUv(2u) * bary.y;
    const float pixel = 2.0 * kTanHalf / float(gl_LaunchSizeEXT.y);
    const float level = log2(gl_HitTEXT * pixel * kTexelsPerUnit);
    colour = textureLod(leaf, uv, level).rgb;
}
//@@ end
