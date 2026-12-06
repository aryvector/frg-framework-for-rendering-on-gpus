//@@ step 10
#version 450
// The sky: a gradient, a sun, the clouds on a flat layer above, and the sea below the horizon. Colours are the bytes
// the target stores, 0 to 1.
layout(set = 0, binding = 1) uniform sampler2D clouds;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 colour;

const float kHorizon = 0.68;                     // the horizon's height, as uv.y
const vec2  kSun     = vec2(0.72, 0.52);         // the sun's middle, in uv
const vec3  kZenith  = vec3(0.16, 0.30, 0.62);
const vec3  kLow     = vec3(0.98, 0.74, 0.52);   // the sky at the horizon
const vec3  kDeep    = vec3(0.05, 0.12, 0.25);   // the sea at the bottom edge

void main()
{
    if (uv.y >= kHorizon)
    {
        // The sea: the horizon's colour, darker, going to deep water; a path of light under the sun.
        const float g    = (uv.y - kHorizon) / (1.0 - kHorizon);
        vec3        sea  = mix(kLow * 0.55, kDeep, sqrt(g));
        const float path = exp(-abs(uv.x - kSun.x) * 30.0) * (1.0 - g) * 0.5;
        colour = vec4(sea + vec3(1.0, 0.8, 0.5) * path, 1.0);
        return;
    }

    // Height above the horizon, 0 at the horizon to 1 at the top edge, and the direction of the ray through the pixel.
    const float h = (kHorizon - uv.y) / kHorizon;
    const vec3  d = normalize(vec3((uv.x - 0.5) * 1.2, h * 0.9, 1.0));

    vec3 sky = mix(kLow, kZenith, pow(h, 0.55));
    const float toSun = length(uv - kSun);
    sky += vec3(1.0, 0.85, 0.6) * exp(-toSun * 9.0) * 0.6;
    sky = mix(sky, vec3(1.0, 0.97, 0.88), 1.0 - smoothstep(0.035, 0.040, toSun));

    // The cloud layer, one unit up: where the ray meets it, scaled to the clouds' image, which repeats.
    const float t       = 1.0 / d.y;
    const vec2  place   = d.xz * t * 0.45 + vec2(0.3, 0.1);
    const float density = texture(clouds, place).r;
    const float cover   = smoothstep(0.46, 0.70, density) * smoothstep(0.0, 0.25, h);
    vec3 cloud = mix(vec3(1.0, 0.92, 0.84), vec3(0.52, 0.48, 0.60), smoothstep(0.55, 0.85, density));
    cloud += vec3(0.4, 0.25, 0.1) * exp(-toSun * 6.0);
    colour = vec4(mix(sky, min(cloud, vec3(1.0)), cover), 1.0);
}
//@@ end
