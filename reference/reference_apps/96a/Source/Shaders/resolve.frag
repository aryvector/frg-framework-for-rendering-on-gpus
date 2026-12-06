#version 460
#extension GL_EXT_nonuniform_qualifier : require

// The second pass: each pixel's texture, sampled now, from what the first pass stored: the coordinate, its two rates
// and the texture's place in the table. Filtered anisotropically, by hand: several samples along the footprint's long
// side, each from a sharper level.
layout(set = 0, binding = 0) uniform sampler2D  uvs;
layout(set = 0, binding = 1) uniform sampler2D  rates;
layout(set = 0, binding = 2) uniform usampler2D places;
layout(set = 1, binding = 0) uniform sampler2D  materials[];

layout(push_constant) uniform Filtering { uint taps; } filtering;   // the most samples along the long side

layout(location = 0) out vec4 colour;

const vec3 kZenith  = vec3(0.20, 0.38, 0.75);   // the sky at the top of the picture
const vec3 kHorizon = vec3(0.80, 0.88, 0.97);   // and at the bottom

// The texture at uv, whose pixel's footprint in it is the two rates dx and dy: as many samples as the long side is
// longer than the short (at most filtering.taps), spread evenly along the long side, each with the long side cut by
// their number, so each is read from the level of a footprint that is about as long as it is wide.
vec3 Anisotropic(uint place, vec2 uv, vec2 dx, vec2 dy)
{
    const bool  xLonger = dot(dx, dx) >= dot(dy, dy);
    const vec2  longer  = xLonger ? dx : dy;
    const vec2  shorter = xLonger ? dy : dx;
    const float ratio   = length(longer) / max(length(shorter), 1e-12);
    const uint  count   = uint(clamp(ceil(ratio), 1.0, float(filtering.taps)));
    const vec2  step    = longer / float(count);
    vec3 sum = vec3(0.0);
    for (uint k = 0u; k < count; ++k)
    {
        const vec2 at = uv + step * (float(k) + 0.5 - 0.5 * float(count));
        sum += textureGrad(materials[nonuniformEXT(place)], at, step, shorter).rgb;
    }
    return sum / float(count);
}

void main()
{
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const uint  place = texelFetch(places, pixel, 0).r;
    if (place == 0u)
    {
        const float down = gl_FragCoord.y / float(textureSize(places, 0).y);
        colour = vec4(mix(kZenith, kHorizon, down), 1.0);
        return;
    }
    const vec2 uv   = texelFetch(uvs, pixel, 0).xy;
    const vec4 rate = texelFetch(rates, pixel, 0);
    colour = vec4(Anisotropic(place - 1u, uv, rate.xy, rate.zw), 1.0);
}
