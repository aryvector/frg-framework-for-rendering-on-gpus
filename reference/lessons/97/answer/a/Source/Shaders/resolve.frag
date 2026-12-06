//@@ step 13
#version 450

// The visibility buffer's second pass, over the right column. Above: every sample's triangle looked up, lit, then the
// lit colours averaged. Below: what the visibility buffer stores, sample 0's id as a colour, and the bar of its bytes.
struct Facet
{
    vec4 normal;
    vec4 albedo;
};
layout(set = 0, binding = 0) uniform usampler2DMS idTarget;
layout(set = 0, binding = 1, std430) readonly buffer Facets
{
    Facet facets[];
};

layout(push_constant) uniform Counts
{
    uint samples;
    uint bytesPerSample;
} counts;

layout(location = 0) out vec4 outColour;

const vec3 kVelvet = vec3(0.035, 0.020, 0.070);
const vec3 kLight  = normalize(vec3(0.35, 0.55, 0.75));     // towards the light
const vec3 kHalf   = normalize(kLight + vec3(0.0, 0.0, 1.0));   // halfway between the light and the viewer
const vec3 kBar    = vec3(0.35, 0.85, 0.95);
const vec3 kTrack  = vec3(0.10, 0.10, 0.14);

vec3 Shade(vec3 albedo, vec3 n)
{
    const float diffuse = max(dot(n, kLight), 0.0);
    const float glint   = pow(max(dot(n, kHalf), 0.0), 48.0);
    return albedo * (0.10 + 0.90 * diffuse) + vec3(1.00, 0.97, 0.90) * 0.8 * glint;
}

// A colour of its own for every id: the id scrambled, three of its bytes.
vec3 IdColour(uint id)
{
    const uint h = id * 2654435761u;
    return vec3(float((h >> 8) & 255u), float((h >> 16) & 255u), float((h >> 24) & 255u)) / 255.0;
}

void main()
{
    const ivec2 size  = textureSize(idTarget);
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const ivec2 texel = pixel % size;
    vec3 colour = vec3(0.0);
    if (pixel.y < size.y)
    {
        for (int s = 0; s < int(counts.samples); ++s)
        {
            const uint id = texelFetch(idTarget, texel, s).r;
            if (id == 0u)
            {
                colour += kVelvet;
                continue;
            }
            const Facet facet = facets[id - 1u];
            colour += Shade(facet.albedo.rgb, facet.normal.xyz);
        }
        colour /= float(counts.samples);
    }
    else
    {
        const uint id = texelFetch(idTarget, texel, 0).r;
        colour = id == 0u ? kVelvet : IdColour(id);
        if (texel.y >= 224 && texel.y < 240 && texel.x >= 8 && texel.x < 248)
        {
            const uint along     = uint(texel.x - 8);
            const uint perSample = 4u * counts.bytesPerSample;   // 4 pixels a byte
            colour = along < perSample * counts.samples && along % perSample != 0u ? kBar : kTrack;
        }
    }
    outColour = vec4(colour, 1.0);
}
//@@ end
