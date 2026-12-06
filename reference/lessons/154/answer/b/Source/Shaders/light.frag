//@@ step 18
#version 460
#extension GL_EXT_ray_query : require

// The light: one invocation for each fragment of the view, at the rate its tile chose. Everything is worked out at one
// point, ShadingPoint(): the pixel's centre at full rate, its fragment area's centre at a coarser one. There it reads
// the G-buffer, asks a ray query towards the sun itself, and adds the filtered bounce: App A's compose, in a fragment
// shader.
//@@ step 19
// Every surface has a fine grain, +1 or -1 at a pixel's centre and 0 on a whole number, so each rate shows.
//@@ step 18
layout(location = 0) out vec4 colour;

layout(set = 0, binding = 0, std140) uniform Scene
{
    mat4 viewProjection;
    vec4 eye;
    vec4 toSun;
    uint frame;
    uint samples;
    uint view;
    uint faults;      // 1: the three planted faults
    vec4 planes[6];   // left, right, top, bottom, near, far: inside where dot(xyz, p) + w >= 0
} scene;
layout(set = 0, binding = 1) uniform accelerationStructureEXT courtyard;
layout(set = 0, binding = 3, rgba8) uniform readonly image2D albedo;
layout(set = 0, binding = 4, rgba32f) uniform readonly image2D position;
layout(set = 0, binding = 5, rgba16f) uniform readonly image2D normal;
layout(set = 1, binding = 0, rgba16f) uniform readonly image2D filtered;   // the filter's result

//@@ step 18 until 19
// Every pixel shaded on its own, at its centre, for now.
vec2 ShadingPoint()
{
    return gl_FragCoord.xy;
}
//@@ step 20
#ifdef DEVICE_RATES
// The GPU applies the rate image: it runs this shader once for each fragment area, and gl_FragCoord is its centre.
vec2 ShadingPoint()
{
    return gl_FragCoord.xy;
}
#else
//@@ step 19
// Emulated: every pixel reads its tile's rate and shades at the centre of the fragment area it falls in, the areas
// laid from the view's corner. All the pixels of an area then get the same colour, as one invocation would give them.
layout(set = 0, binding = 6, r8ui) uniform readonly uimage2D rates;

vec2 ShadingPoint()
{
    const uint code = imageLoad(rates, ivec2(gl_FragCoord.xy) / 8).r;
    const vec2 size = vec2(float(1u << ((code >> 2) & 3u)), float(1u << (code & 3u)));
    return (floor(gl_FragCoord.xy / size) + 0.5) * size;
}
//@@ step 20
#endif
//@@ step 18

const vec3 kSun = vec3(1.8, 1.7, 1.5);   // App A's
const vec3 kHorizon = vec3(0.78, 0.82, 0.86), kZenith = vec3(0.30, 0.45, 0.75);

// Lesson 129's OffsetRayOrigin, in GLSL.
vec3 OffsetRayOrigin(vec3 p, vec3 n)
{
    const ivec3 of = ivec3(256.0 * n);
    const vec3  stepped = intBitsToFloat(floatBitsToInt(p) + ivec3(p.x < 0.0 ? -of.x : of.x, p.y < 0.0 ? -of.y : of.y,
                                                                    p.z < 0.0 ? -of.z : of.z));
    return vec3(abs(p.x) < 1.0 / 32.0 ? p.x + n.x / 65536.0 : stepped.x,
                abs(p.y) < 1.0 / 32.0 ? p.y + n.y / 65536.0 : stepped.y,
                abs(p.z) < 1.0 / 32.0 ? p.z + n.z / 65536.0 : stepped.z);
}

bool SeesSun(vec3 p, vec3 n)
{
    rayQueryEXT q;
    rayQueryInitializeEXT(q, courtyard, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF,
                          OffsetRayOrigin(p, n), 0.0, scene.toSun.xyz, 100.0);
    while (rayQueryProceedEXT(q)) {}
    return rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT;
}

//@@ step 19
// The surfaces' grain, finer than a pixel can be shaded coarsely: +1 or -1 at a pixel's centre, 0 on a whole number.
float Grain(vec2 p)
{
    return 0.5 * (sin(3.14159265 * mod(p.x, 2.0)) + sin(3.14159265 * mod(p.y, 2.0)));
}
//@@ step 18

vec3 Show(vec3 x) { return pow(x / (1.0 + x), vec3(1.0 / 2.2)); }

vec3 Sky(vec2 at)
{
    const vec2 ndc = at / float(scene.view) * 2.0 - 1.0;
    const vec4 far = inverse(scene.viewProjection) * vec4(ndc, 1.0, 1.0);
    const vec3 d   = normalize(far.xyz / far.w - scene.eye.xyz);
    return mix(kHorizon, kZenith, clamp(d.y * 2.0, 0.0, 1.0));
}

void main()
{
    const vec2  point = ShadingPoint();
    const ivec2 at    = ivec2(point);   // the pixel whose G-buffer is shaded
    const vec4  p     = imageLoad(position, at);
    if (p.w < 0.0)
    {
        colour = vec4(Sky(point), 1.0);
        return;
    }
    const vec3 n = imageLoad(normal, at).xyz;
//@@ step 18 until 19
    const vec3 a = imageLoad(albedo, at).rgb;
//@@ step 19
    const vec3 a = imageLoad(albedo, at).rgb * (1.0 + 0.25 * Grain(point));
//@@ step 18
    float sun = max(dot(n, scene.toSun.xyz), 0.0);
    if (sun > 0.0 && !SeesSun(p.xyz, n))
        sun = 0.0;
    colour = vec4(Show(a * (kSun * sun + imageLoad(filtered, at).rgb)), 1.0);
}
//@@ end
