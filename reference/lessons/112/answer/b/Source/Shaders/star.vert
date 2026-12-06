//@@ step 14
#version 450
// Telescope: the shape from the command (the vertex's place in the pool), the star from the instance list.
struct Star
{
    vec2  centre;
    float radius;
    uint  mesh;
};
layout(std430, set = 0, binding = 0) readonly buffer Stars
{
    Star stars[];
};
layout(std430, set = 0, binding = 1) readonly buffer Draws
{
    uint  listSize;
    uint  pad0, pad1, pad2;
    uvec4 commands[4];
    uint  instances[];
};

layout(location = 0) in vec2 inPosition;   // a point of the star on the unit circle, or a corner within it
layout(location = 1) in vec3 inColour;
layout(location = 0) out vec3 vColour;

void main()
{
    Star s = stars[instances[gl_InstanceIndex]];
    vec2 sky = s.centre + s.radius * inPosition;   // in the sky's pixels, 512 x 384
    gl_Position = vec4(sky / vec2(256.0, 192.0) - 1.0, 0.0, 1.0);
    vColour = inColour;
}
//@@ end
