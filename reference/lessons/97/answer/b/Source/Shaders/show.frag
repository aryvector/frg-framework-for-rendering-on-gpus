//@@ step 17
#version 450

// The second pass: four panels, the ball lit from its normal as each way stored it; under each, two bars.
layout(set = 0, binding = 0) uniform sampler2D albedoTarget;
layout(set = 0, binding = 1) uniform sampler2D floatsTarget;
layout(set = 0, binding = 2) uniform sampler2D bytesTarget;
layout(set = 0, binding = 3) uniform sampler2D oct8Target;
layout(set = 0, binding = 4) uniform sampler2D oct16Target;

layout(push_constant) uniform Bars
{
    uint  bytes[4];
    float worst[4];
    float shine;
} bars;

layout(location = 0) out vec4 outColour;

const vec3 kNight  = vec3(0.020, 0.030, 0.050);
const vec3 kLight  = normalize(vec3(0.80, 0.90, 0.70));              // towards the light
const vec3 kViewer = normalize(vec3(3.6, 1.1, 0.9));                 // towards the camera
const vec3 kHalf   = normalize(kLight + kViewer);
//@@ step 18
const vec3 kBytes  = vec3(0.98, 0.80, 0.30);
const vec3 kWorst  = vec3(0.95, 0.35, 0.30);
const vec3 kTrack  = vec3(0.10, 0.10, 0.14);
//@@ step 17

// The square -1..1 back to the unit vector: where |x| + |y| is above 1 the point is in a folded corner, the lower half.
vec3 OctDecode(vec2 e)
{
    vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return normalize(n);
}

vec3 Shade(vec3 albedo, vec3 n)
{
    const float diffuse = max(dot(n, kLight), 0.0);
    const float glint   = pow(max(dot(n, kHalf), 0.0), bars.shine);
    return albedo * (0.06 + 0.70 * diffuse) + vec3(1.00, 0.78, 0.62) * 0.9 * glint;
}

void main()
{
    const ivec2 size  = textureSize(albedoTarget, 0);
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const ivec2 texel = pixel % size;
    const int   way   = pixel.x / size.x + 2 * (pixel.y / size.y);

    vec3 colour = kNight;
    const vec4 albedo = texelFetch(albedoTarget, texel, 0);
    if (albedo.a >= 0.5)
    {
        vec3 n;
        if (way == 0)
            n = normalize(texelFetch(floatsTarget, texel, 0).xyz);
        else if (way == 1)
            n = normalize(texelFetch(bytesTarget, texel, 0).xyz * 2.0 - 1.0);
        else if (way == 2)
            n = OctDecode(texelFetch(oct8Target, texel, 0).xy * 2.0 - 1.0);
        else
            n = OctDecode(texelFetch(oct16Target, texel, 0).xy * 2.0 - 1.0);
        colour = Shade(albedo.rgb, n);
    }
//@@ step 18
    // The bars: the bytes, 16 pixels a byte; under it the worst angle, 200 pixels a degree.
    if (texel.x >= 8 && texel.x < 248)
    {
        const float along = float(texel.x - 8);
        if (texel.y >= 228 && texel.y < 236)
            colour = along < 16.0 * float(bars.bytes[way]) ? kBytes : kTrack;
        if (texel.y >= 240 && texel.y < 248)
            colour = along < 200.0 * bars.worst[way] ? kWorst : kTrack;
    }
//@@ step 17
    outColour = vec4(colour, 1.0);
}
//@@ end
