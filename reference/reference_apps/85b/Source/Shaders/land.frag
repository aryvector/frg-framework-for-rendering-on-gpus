#version 450
// A surface's colour: its material, read from the table by its slot, from low to high up the surface, lit by the sun.
layout(location = 0) in vec3 world;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in float along;
layout(location = 3) flat in uint slot;

struct Material
{
    vec4 low;
    vec4 high;
};

layout(std430, set = 0, binding = 1) readonly buffer Materials
{
    Material materials[12];
};

layout(std430, set = 0, binding = 2) readonly buffer Frustum
{
    vec4 planes[6];
};

layout(push_constant) uniform Draw
{
    mat4  viewProjection;
    uint  slots[8];
    float dot;
    uint  grey;
    uint  wedge;
} draw;

layout(location = 0) out vec4 outColour;

const vec3 kSun = normalize(vec3(0.4, 0.8, 0.45));

void main()
{
    Material material = materials[slot];
    vec3 colour = mix(material.low.rgb, material.high.rgb, along);
    if (draw.dot == 0.0)
        colour *= 0.5 + 0.5 * max(dot(normalize(worldNormal), kSun), 0.0);
    if (draw.wedge == 1u)
    {
        // The map's ground: darker where the camera's planes leave it out.
        bool inside = true;
        for (int p = 0; p < 6; ++p)
            inside = inside && dot(planes[p].xyz, world) + planes[p].w >= 0.0;
        if (!inside)
            colour *= 0.55;
    }
    outColour = vec4(colour, 1.0);
}
