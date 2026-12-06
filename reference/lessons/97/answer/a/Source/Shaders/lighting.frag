//@@ step 12
#version 450

// The G-buffer's second pass, over the left column. Above: every sample lit from its 12 bytes, then the lit colours
// averaged. Below: what the G-buffer stores, sample 0's normal as a colour, and the bar of its bytes a pixel.
layout(set = 0, binding = 0) uniform sampler2DMS albedoTarget;
layout(set = 0, binding = 1) uniform sampler2DMS normalTarget;

layout(push_constant) uniform Counts
{
    uint samples;
    uint bytesPerSample;
} counts;

layout(location = 0) out vec4 outColour;

const vec3 kVelvet = vec3(0.035, 0.020, 0.070);
const vec3 kLight  = normalize(vec3(0.35, 0.55, 0.75));     // towards the light
const vec3 kHalf   = normalize(kLight + vec3(0.0, 0.0, 1.0));   // halfway between the light and the viewer
const vec3 kBar    = vec3(0.98, 0.80, 0.30);
const vec3 kTrack  = vec3(0.10, 0.10, 0.14);

vec3 Shade(vec3 albedo, vec3 n)
{
    const float diffuse = max(dot(n, kLight), 0.0);
    const float glint   = pow(max(dot(n, kHalf), 0.0), 48.0);
    return albedo * (0.10 + 0.90 * diffuse) + vec3(1.00, 0.97, 0.90) * 0.8 * glint;
}

void main()
{
    const ivec2 size  = textureSize(albedoTarget);
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const ivec2 texel = pixel % size;
    vec3 colour = vec3(0.0);
    if (pixel.y < size.y)
    {
        for (int s = 0; s < int(counts.samples); ++s)
        {
            const vec3 albedo = texelFetch(albedoTarget, texel, s).rgb;
            const vec3 n      = texelFetch(normalTarget, texel, s).xyz;
            colour += dot(n, n) < 0.25 ? kVelvet : Shade(albedo, normalize(n));
        }
        colour /= float(counts.samples);
    }
    else
    {
        const vec3 n = texelFetch(normalTarget, texel, 0).xyz;
        colour = dot(n, n) < 0.25 ? kVelvet : normalize(n) * 0.5 + 0.5;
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
