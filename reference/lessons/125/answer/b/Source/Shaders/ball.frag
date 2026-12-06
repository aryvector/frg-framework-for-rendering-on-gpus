//@@ step 15
#version 460
// A ball: its colour, lit by the sun, with a highlight.

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in vec2 uv;

layout(set = 0, binding = 1) uniform Camera { mat4 viewProjection; vec4 eye; } camera;
layout(push_constant) uniform Draw { mat4 model; vec4 colour; } draw;

layout(location = 0) out vec4 outColour;

const vec3  kSun     = normalize(vec3(0.5, 0.9, 0.6));   // towards the sun
const float kAmbient = 0.25;

// The colour a ball's point sends towards an eye in direction toEye: its colour lit by the sun, and a highlight.
vec3 Shade(vec3 albedo, vec3 n, vec3 toEye)
{
    const vec3 h = normalize(kSun + toEye);
    return albedo * (kAmbient + (1.0 - kAmbient) * max(dot(n, kSun), 0.0)) + 0.35 * pow(max(dot(n, h), 0.0), 60.0);
}

void main()
{
    outColour = vec4(Shade(draw.colour.rgb, normalize(worldNormal), normalize(camera.eye.xyz - worldPosition)), 1.0);
}
//@@ end
