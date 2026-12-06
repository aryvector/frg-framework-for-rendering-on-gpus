//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require
// The flat: wet salt, its colour lit by the sun and the sky, and a mirror of the sky as much as Fresnel says.

struct Ray { vec3 colour; uint depth; };   // what every ray brings back; depth: how many surfaces it left before
layout(location = 0) rayPayloadInEXT Ray ray;     // the ray that hit here
//@@ step 18
layout(location = 1) rayPayloadEXT Ray next;      // the rays sent from here

layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(push_constant) uniform Settings { uint rayStart; } settings;   // --ray_start: 0 offset, 1 tmin
//@@ step 17
layout(shaderRecordEXT, std430) buffer Material { vec4 colour; vec4 centre; } material;   // this hit record's data

const vec3  kSun       = normalize(vec3(-0.5, 0.16, -1.0));   // towards the sun: sky.rmiss's
const vec3  kSunLight  = vec3(1.25, 1.05, 0.85);
const vec3  kSkyLight  = vec3(0.22, 0.24, 0.30);
//@@ step 18
const float kStart     = 0.001;                               // --ray_start tmin: the fixed tmin
const uint  kColourRay = 0u, kShadowRay = 1u, kRayTypes = 2u;  // sbtRecordOffset, and sbtRecordStride

// Lesson 129's OffsetRayOrigin: p moved off its surface along the unit normal n, by float steps.
vec3 OffsetRayOrigin(vec3 p, vec3 n)
{
    const ivec3 of = ivec3(256.0 * n);
    const vec3  stepped = intBitsToFloat(floatBitsToInt(p) + ivec3(p.x < 0.0 ? -of.x : of.x, p.y < 0.0 ? -of.y : of.y,
                                                                    p.z < 0.0 ? -of.z : of.z));
    return vec3(abs(p.x) < 1.0 / 32.0 ? p.x + n.x / 65536.0 : stepped.x,
                abs(p.y) < 1.0 / 32.0 ? p.y + n.y / 65536.0 : stepped.y,
                abs(p.z) < 1.0 / 32.0 ? p.z + n.z / 65536.0 : stepped.z);
}

// A ray from the surface at p, normal n, along d: the colour it brings back. Shadow rays bring back 1 or 0.
vec3 Trace(vec3 p, vec3 n, vec3 d, uint rayType)
{
    const vec3  origin = settings.rayStart == 0u ? OffsetRayOrigin(p, n) : p;
    const float tmin   = settings.rayStart == 0u ? 0.0 : kStart;
    const uint  flags  = rayType == kShadowRay ? gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT : gl_RayFlagsOpaqueEXT;
    next.colour = vec3(0.0);
    next.depth  = ray.depth + 1u;
    traceRayEXT(scene, flags, 0xFF, rayType, kRayTypes, rayType, origin, tmin, d, 10000.0, 1);
    return next.colour;
}
//@@ step 17

// Sunlight and skylight on a surface of this record's colour.
//@@ step 18
// The sun only where a shadow ray reaches it; none sent from a ray already two surfaces deep.
//@@ step 17
vec3 Lit(vec3 p, vec3 n)
{
    const float facing = dot(n, kSun);
//@@ step 17 until 18
    const vec3  sun    = kSunLight * max(facing, 0.0);
//@@ step 18
    const vec3  sun    = facing > 0.0 && ray.depth < 2u ? kSunLight * facing * Trace(p, n, kSun, kShadowRay) : vec3(0.0);
//@@ step 17
    return material.colour.rgb * (sun + kSkyLight);
}

void main()
{
    const vec3  p = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    const vec3  n = normalize(mat3(gl_ObjectToWorldEXT) * vec3(0.0, 1.0, 0.0));   // the square's up, turned by its instance
//@@ step 17 until 19
    ray.colour = Lit(p, n);
//@@ step 19
    const vec3  v = -gl_WorldRayDirectionEXT;
    const float cosine  = max(dot(n, v), 0.0);
    const float fresnel = 0.04 + 0.96 * pow(1.0 - cosine, 5.0);   // Schlick, with Lesson 38's F0 of 0.04
    const vec3  diffuse = Lit(p, n);
    const vec3  mirror  = ray.depth == 0u ? Trace(p, n, reflect(-v, n), kColourRay) : diffuse;
    ray.colour = mix(diffuse, mirror, fresnel);
//@@ step 17
}
//@@ end
