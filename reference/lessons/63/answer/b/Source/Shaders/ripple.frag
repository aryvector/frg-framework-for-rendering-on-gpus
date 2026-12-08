//@@ step 16
#version 450
//@@ step 16 until 20
// Still water, until Step 21: every pixel the trough's colour.
layout(location = 0) out vec4 colour;

const vec3 kTrough = vec3(0.02, 0.10, 0.22);

void main()
{
    colour = vec4(kTrough, 1.0);
}
//@@ step 20
// The ripple: each pixel finds the ring its distance from the centre falls in, and how far across it, and is coloured
// as a crest in the middle of the ring and a trough at its edges, fading outwards. Left of the centre, the rings as
// made; from the centre's column rightwards, smoothed.
layout(std430, set = 0, binding = 0) readonly buffer Rings
{
    uvec4 ring[64];   // as made: inner radius, width; smoothed: inner radius, width. All in quarter pixels.
} rings;

layout(push_constant) uniform Centre
{
    vec2 centre;      // pixels
} push;

layout(location = 0) out vec4 colour;

const vec3 kTrough = vec3(0.02, 0.10, 0.22);
const vec3 kFoam   = vec3(0.75, 0.95, 1.00);   // the crest of an even ring
const vec3 kSky    = vec3(0.20, 0.62, 0.92);   // the crest of an odd ring

void main()
{
    const float d = 4.0 * distance(gl_FragCoord.xy, push.centre);   // quarter pixels
    const bool smoothed = gl_FragCoord.x >= push.centre.x;
    for (int i = 0; i < 64; ++i)
    {
        const uvec2 r = smoothed ? rings.ring[i].zw : rings.ring[i].xy;
        const float inner = float(r.x);
        const float width = float(r.y);
        if (d >= inner && d < inner + width)
        {
            const float across = (d - inner) / width;                 // 0 at the inner edge, 1 at the outer
            const float crest = (0.5 - 0.5 * cos(6.28318530718 * across)) * (1.0 - float(i) / 80.0);
            colour = vec4(mix(kTrough, i % 2 == 0 ? kFoam : kSky, crest), 1.0);
            return;
        }
    }
    colour = vec4(0.0, 0.0, 0.0, 1.0);                                // past the last ring
}
//@@ end
