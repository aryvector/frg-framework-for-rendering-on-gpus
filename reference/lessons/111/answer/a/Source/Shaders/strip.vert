//@@ step 9
#version 450
// The strip: slot k of the sorted list is a quad 2 pixels wide, from x = 2k, rows 488 to 503, grey by its key's high
// byte: dark far, bright near. Sorted, the strip brightens from left to right.
layout(std430, set = 0, binding = 2) readonly buffer Sorted
{
    uvec2 sorted[256];
};

layout(location = 0) out vec3 colour;

const vec2 kCorners[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));

void main()
{
    const vec2 corner = kCorners[gl_VertexIndex];
    const vec2 pixel = vec2(2.0 * float(gl_InstanceIndex), 488.0) + corner * vec2(2.0, 16.0);
    colour = vec3(float(sorted[gl_InstanceIndex].x >> 8u) / 255.0);
    gl_Position = vec4(pixel / vec2(512.0) * 2.0 - 1.0, 0.0, 1.0);
}
//@@ end
