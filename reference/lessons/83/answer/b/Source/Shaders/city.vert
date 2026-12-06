//@@ step 20
#version 450
// One vertex of a building (or of the ground): its mesh's vertex, scaled and moved to the building its instance is.
layout(location = 0) in vec3 position;   // the mesh's: foot at y = 0, x and z from -0.5 to 0.5, top at y = 1
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;

struct Building
{
    vec4 place;    // x and z of the middle of its foot, its width, its height
    vec4 colour;   // its walls, as stored; w is 1 for a building, 0 for the ground
};

layout(std430, set = 0, binding = 0) readonly buffer Buildings
{
    Building buildings[];
};

layout(push_constant) uniform Camera
{
    mat4 viewProjection;
} camera;

layout(location = 0) out vec3 world;
layout(location = 1) flat out vec3 faceNormal;
layout(location = 2) flat out vec4 walls;
layout(location = 3) flat out uint building;

void main()
{
    Building b = buildings[gl_InstanceIndex];   // gl_InstanceIndex is the command's firstInstance: its building
    vec3 size = vec3(b.place.z, b.place.w, b.place.z);
    world = vec3(b.place.x, 0.0, b.place.y) + position * size;
    faceNormal = normalize(normal / max(size, vec3(1e-3)));
    walls = b.colour;
    building = uint(gl_InstanceIndex);
    gl_Position = camera.viewProjection * vec4(world, 1.0);
}
//@@ end
