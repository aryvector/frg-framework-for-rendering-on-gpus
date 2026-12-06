//@@ step 11
#version 450
// The street: round cobbles in a running bond, lit by the lamp (Blinn-Phong) and a little moonlight. Everything is
// worked out at one point, ShadingPoint(): the pixel's centre at full rate, its fragment area's centre at a coarser one.
layout(location = 0) out vec4 colour;

layout(set = 0, binding = 1) uniform sampler1D beam;

layout(push_constant) uniform Lamp
{
    vec2  foot;
    float height;
    float radius;
} lamp;

//@@ step 11 until 12
// Every pixel shaded on its own, at its centre, for now.
vec2 ShadingPoint()
{
    return gl_FragCoord.xy;
}
//@@ step 13
#ifdef DEVICE_RATES
// The GPU applies the rate image: it runs this shader once for each fragment area, and gl_FragCoord is its centre.
vec2 ShadingPoint()
{
    return gl_FragCoord.xy;
}
#else
//@@ step 12
// Emulated: every pixel reads its tile's rate and shades at the centre of the fragment area it falls in, the areas
// laid from the target's corner. All the pixels of an area then get the same colour, as one invocation would give them.
layout(set = 0, binding = 0, r8ui) uniform readonly uimage2D rates;

vec2 ShadingPoint()
{
    const uint code = imageLoad(rates, ivec2(gl_FragCoord.xy) / 8).r;
    const vec2 size = vec2(float(1u << ((code >> 2) & 3u)), float(1u << (code & 3u)));
    return (floor(gl_FragCoord.xy / size) + 0.5) * size;
}
//@@ step 13
#endif
//@@ step 11

// The stone's grain, finer than a pixel can be shaded coarsely: +1 or -1 at a pixel's centre, 0 on a whole number.
float Grain(vec2 p)
{
    return 0.5 * (sin(3.14159265 * mod(p.x, 2.0)) + sin(3.14159265 * mod(p.y, 2.0)));
}

// A number from 0 to 1 for a cobble, the same on every GPU: integer arithmetic only.
float Hash(uvec2 cell)
{
    uint h = cell.x * 0x8DA6B343u ^ cell.y * 0xD8163841u;
    h ^= h >> 13;
    h *= 0x5BD1E995u;
    h ^= h >> 15;
    return float(h & 1023u) / 1023.0;
}

const float kCell = 32.0;   // a cobble's cell, in pixels; every other row shifted by half a cell
const float kStone = 14.0;  // a cobble's radius
const float kDome = 6.0;    // how high its middle stands

void main()
{
    const vec2 p = ShadingPoint();

    // Which cobble, and where in it.
    const float row   = floor(p.y / kCell);
    const vec2  q     = vec2(p.x + mod(row, 2.0) * kCell * 0.5, p.y);
    const vec2  cell  = floor(q / kCell);
    const vec2  local = q - (cell + 0.5) * kCell;
    vec3 albedo = vec3(0.20, 0.19, 0.18);   // the mortar between
    vec3 N      = vec3(0.0, 0.0, 1.0);
    if (dot(local, local) < kStone * kStone)
    {
        // A dome, height kDome (1 - r^2 / kStone^2): its slope across and down is -2 kDome local / kStone^2.
        albedo = vec3(0.56, 0.52, 0.47) * (0.75 + 0.5 * Hash(uvec2(cell)));
        N      = normalize(vec3(2.0 * kDome * local / (kStone * kStone), 1.0));
    }
    albedo *= 1.0 + 0.3 * Grain(p);

    // Blinn-Phong (Lesson 09): the lamp's light along its beam, the camera straight above.
    const vec3  L     = normalize(vec3(lamp.foot, lamp.height) - vec3(p, 0.0));
    const vec3  V     = vec3(0.0, 0.0, 1.0);
    const vec3  H     = normalize(L + V);
    const float u     = distance(p, lamp.foot) / lamp.radius;
    const vec3  light = vec3(1.0, 0.86, 0.62) * textureLod(beam, u, 0.0).r;
    const vec3  moon  = vec3(0.16, 0.18, 0.26);
    const vec3  lit   = (moon + max(dot(N, L), 0.0) * light) * albedo + pow(max(dot(N, H), 0.0), 32.0) * light * 0.5;
    colour = vec4(lit, 1.0);
}
//@@ end
