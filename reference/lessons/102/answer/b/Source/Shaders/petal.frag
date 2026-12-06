//@@ step 16
#version 450
// The ground and the petals, worked out from one point, ShadingPoint(): the pixel's centre at full rate, its fragment
// area's centre at a coarser one. No input is interpolated: everything comes from that point.
layout(location = 0) out vec4 colour;

layout(set = 0, binding = 0) uniform Slice
{
    vec4 colour;
    vec4 shape;   // petals (0: the ground), inner radius, outer radius, turn (radians)
} slice;

layout(push_constant) uniform Canvas
{
    vec2 centre;
} canvas;

//@@ step 16 until 17
// Every pixel shaded on its own, at its centre, for now.
vec2 ShadingPoint()
{
    return gl_FragCoord.xy;
}
//@@ step 18
#ifdef DEVICE_RATES
// The GPU applies the rate image: it runs this shader once for each fragment area, and gl_FragCoord is its centre.
vec2 ShadingPoint()
{
    return gl_FragCoord.xy;
}
#else
//@@ step 17
// Emulated: every pixel reads its tile's rate and shades at the centre of the fragment area it falls in, the areas
// laid from the target's corner.
layout(set = 0, binding = 1) uniform usampler2D rates;

vec2 ShadingPoint()
{
    const uint code = texelFetch(rates, ivec2(gl_FragCoord.xy) / 8, 0).r;
    const vec2 size = vec2(float(1u << ((code >> 2) & 3u)), float(1u << (code & 3u)));
    return (floor(gl_FragCoord.xy / size) + 0.5) * size;
}
//@@ step 18
#endif
//@@ step 16

const float kPi = 3.14159265;

// A grain finer than a pixel can be shaded coarsely: +1 or -1 at a pixel's centre, 0 on a whole number.
float Grain(vec2 p)
{
    return 0.5 * (sin(kPi * mod(p.x, 2.0)) + sin(kPi * mod(p.y, 2.0)));
}

void main()
{
    const vec2  p = ShadingPoint();
    const vec2  d = p - canvas.centre;
    const float r = length(d);
    vec3 c;
    if (slice.shape.x == 0.0)
        c = slice.colour.rgb * (1.6 - r / 300.0);   // the ground: lighter towards the middle
    else
    {
        // Where in its petal: across, from the petal's middle line (0) to its edge (1); along, from inner to outer.
        const float sector = 2.0 * kPi / slice.shape.x;
        const float a      = atan(d.x, -d.y) - slice.shape.w;
        const float off    = mod(a + 0.5 * sector, sector) - 0.5 * sector;
        const float t      = clamp((r - slice.shape.y) / (slice.shape.z - slice.shape.y), 0.0, 1.0);
        const float halfWidth = max(0.5 * sector * 0.92 * sin(kPi * t), 1e-4);
        const float side      = min(abs(off) / halfWidth, 1.0);
        c = slice.colour.rgb * (0.55 + 0.45 * (1.0 - side * side)) * (0.8 + 0.2 * t);
    }
    colour = vec4(c * (1.0 + 0.3 * Grain(p)), 1.0);
}
//@@ end
