//@@ step 10
#version 450
// One corner of an ember's quad, which faces the camera. Instance k draws the ember in slot k of the sorted list, so
// the embers are drawn far to near.
struct Ember
{
    float radius;
    float angle;
    float height;
    float spin;
    vec3  colour;
    float size;
};

layout(std430, set = 0, binding = 0) readonly buffer Embers
{
    Ember embers[256];
};

layout(std430, set = 0, binding = 1) readonly buffer Now
{
    vec4 now[256];
};

layout(std430, set = 0, binding = 2) readonly buffer Sorted
{
    uvec2 sorted[256];
};

layout(push_constant) uniform Camera
{
    mat4 view;
    mat4 projection;
} camera;

layout(location = 0) out vec2 local;          // -1 to 1 across the quad
layout(location = 1) flat out vec3 colour;

const vec2 kCorners[6] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));

void main()
{
    const uint ember = sorted[gl_InstanceIndex].y;
    const vec2 corner = kCorners[gl_VertexIndex];
    vec4 centre = camera.view * vec4(now[ember].xyz, 1.0);
    centre.xy += corner * now[ember].w;
    local = corner;
    colour = embers[ember].colour;
    gl_Position = camera.projection * centre;
}
//@@ end
