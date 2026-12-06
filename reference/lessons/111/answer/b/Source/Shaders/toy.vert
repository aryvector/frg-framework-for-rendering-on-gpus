//@@ step 13
#version 450
// One vertex of a toy: its shape's vertex, turned, scaled by the toy's radius and moved to its centre. Which toy: the
// sorted list's slot gl_InstanceIndex, which counts on from the command's firstInstance.
layout(location = 0) in vec3 position;   // the shape's: inside a sphere of radius 1
layout(location = 1) in vec3 normal;

struct Toy
{
    vec3  centre;
    float radius;
    uint  material;
    uint  shape;
    float tint;
    uint  unused;
};

layout(std430, set = 0, binding = 0) readonly buffer Toys
{
    Toy toys[256];
};

layout(std430, set = 0, binding = 3) readonly buffer Sorted
{
    uint sorted[256];
};

layout(push_constant) uniform Camera
{
    mat4 viewProjection;
} camera;

layout(location = 0) out vec3 worldNormal;
layout(location = 1) flat out float tint;

void main()
{
    const uint t = sorted[gl_InstanceIndex];
    const float a = 1.3 * float(t);   // every toy turned its own way about y
    const mat3 turn = mat3(cos(a), 0.0, -sin(a), 0.0, 1.0, 0.0, sin(a), 0.0, cos(a));
    worldNormal = turn * normal;
    tint = toys[t].tint;
    gl_Position = camera.viewProjection * vec4(toys[t].centre + toys[t].radius * (turn * position), 1.0);
}
//@@ end
