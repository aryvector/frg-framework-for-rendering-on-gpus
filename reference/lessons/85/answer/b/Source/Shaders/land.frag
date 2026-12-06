//@@ step 16
#version 450
//@@ step 16 until 17
// A surface's colour, by what it is, lit by the sun. A stand-in: Step 17's table of materials replaces the colours.
//@@ step 17
// A surface's colour: its material, read from the table by its slot, from low to high up the surface, lit by the sun.
//@@ step 16
layout(location = 0) in vec3 world;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in float along;
//@@ step 16 until 17
layout(location = 3) flat in uint what;
//@@ step 17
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
//@@ step 19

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
//@@ step 16

layout(location = 0) out vec4 outColour;

const vec3 kSun = normalize(vec3(0.4, 0.8, 0.45));
//@@ step 16 until 17
const vec3 kStandIn[5] = vec3[5](vec3(0.35, 0.26, 0.18), vec3(0.3, 0.55, 0.3), vec3(0.34, 0.55, 0.27),
                                 vec3(0.45, 0.46, 0.5), vec3(0.95, 0.97, 1.0));
//@@ step 16

void main()
{
//@@ step 16 until 17
    vec3 colour = kStandIn[what] * (0.75 + 0.25 * along);
//@@ step 17
    Material material = materials[slot];
    vec3 colour = mix(material.low.rgb, material.high.rgb, along);
//@@ step 16 until 19
    colour *= 0.5 + 0.5 * max(dot(normalize(worldNormal), kSun), 0.0);
//@@ step 19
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
//@@ step 16
    outColour = vec4(colour, 1.0);
}
//@@ end
