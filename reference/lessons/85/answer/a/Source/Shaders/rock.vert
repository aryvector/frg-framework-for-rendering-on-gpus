//@@ step 10
#version 450
// One vertex of a rock (or of the planet): its mesh's vertex, turned, scaled by the rock's radius and moved to its
// centre. Which rock: gl_InstanceIndex, the firstInstance of the command that draws it.
layout(location = 0) in vec3 position;   // the mesh's: inside a sphere of radius 1
layout(location = 1) in vec3 normal;

struct Rock
{
    vec3  centre;
    float radius;
    vec3  colour;
    uint  shape;
};

layout(std430, set = 0, binding = 0) readonly buffer Rocks
{
    Rock rocks[];
};

layout(push_constant) uniform Camera
{
    mat4 viewProjection;
} camera;

layout(location = 0) out vec3 worldNormal;
layout(location = 1) out float height;         // the mesh's own y, for the planet's bands
layout(location = 2) flat out vec3 colour;
layout(location = 3) flat out uint shape;

// Every rock tumbles its own way: a turn about y, then one about x, both from its number.
mat3 Spin(uint rock)
{
    float a = 2.4 * float(rock), b = 1.7 * float(rock);
    mat3 aboutY = mat3(cos(a), 0.0, -sin(a), 0.0, 1.0, 0.0, sin(a), 0.0, cos(a));
    mat3 aboutX = mat3(1.0, 0.0, 0.0, 0.0, cos(b), sin(b), 0.0, -sin(b), cos(b));
    return aboutX * aboutY;
}

void main()
{
    Rock rock = rocks[gl_InstanceIndex];
    mat3 spin = rock.shape == 3u ? mat3(1.0) : Spin(uint(gl_InstanceIndex));
    vec3 world = rock.centre + rock.radius * (spin * position);
    worldNormal = spin * normal;
    height = position.y;
    colour = rock.colour;
    shape = rock.shape;
    gl_Position = camera.viewProjection * vec4(world, 1.0);
}
//@@ end
