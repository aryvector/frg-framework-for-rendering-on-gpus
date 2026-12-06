#version 450
// The practice scene's fragment shader: the object's texture, lit by one directional light.
layout(location = 0) in vec3 inNormal;
layout(location = 1) in vec2 inUv;

layout(set = 0, binding = 0) uniform Camera { mat4 viewProjection; vec4 lightDirection; } camera;
layout(set = 0, binding = 1) uniform sampler2D albedo;

layout(location = 0) out vec4 outColor;

void main()
{
    const vec3 colour = texture(albedo, inUv).rgb;
    const float light = max(dot(normalize(inNormal), -camera.lightDirection.xyz), 0.0);
    // Alpha is left at zero: with blending off, nothing reads it. (Remember that.)
    outColor = vec4(colour * (0.3 + 0.7 * light), 0.0);
}
