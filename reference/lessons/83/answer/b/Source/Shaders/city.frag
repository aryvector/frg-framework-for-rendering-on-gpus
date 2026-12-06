//@@ step 20
#version 450
// A wall lit by the low sun, with windows two units wide and three tall, some lit; a roof darker; the ground plain.
layout(location = 0) in vec3 world;
layout(location = 1) flat in vec3 faceNormal;
layout(location = 2) flat in vec4 walls;
layout(location = 3) flat in uint building;

layout(location = 0) out vec4 colour;

const vec3 kSun = normalize(vec3(-0.6, 0.5, 0.65));

uint Hash(uint x)
{
    uint state = x * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

void main()
{
    vec3 c = walls.rgb * (0.35 + 0.65 * max(dot(faceNormal, kSun), 0.0));
    if (walls.w > 0.5 && abs(faceNormal.y) < 0.01)
    {
        float across = abs(faceNormal.x) > 0.5 ? world.z : world.x;
        vec2 cell = vec2(across / 2.0, world.y / 3.0);
        vec2 f = fract(cell);
        if (world.y > 1.5 && f.x > 0.25 && f.x < 0.75 && f.y > 0.3 && f.y < 0.75)
        {
            ivec2 i = ivec2(floor(cell));
            uint h = Hash(building * 7919u + uint(i.x + 1000) * 131u + uint(i.y));
            c = (h & 255u) < 100u ? vec3(1.0, 0.82, 0.48) : vec3(0.13, 0.16, 0.22);
        }
    }
    colour = vec4(c, 1.0);
}
//@@ end
