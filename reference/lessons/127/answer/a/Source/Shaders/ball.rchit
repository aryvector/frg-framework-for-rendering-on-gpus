//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require

// The balls' hit group (record 1 of the hit region): each ball's colour by its custom index, lit by the sun unless
// something is in the way.
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(push_constant) uniform Sun
{
    vec4 toSun;   // xyz: the direction towards the sun, normalised
} sun;

layout(location = 0) rayPayloadInEXT vec3 colour;
layout(location = 1) rayPayloadEXT uint shadowed;

const float kAmbient = 0.25;
const vec3  kBalls[3] = vec3[3](vec3(0.85, 0.20, 0.15), vec3(0.95, 0.75, 0.20), vec3(0.20, 0.45, 0.85));

// How much sun reaches the point: the cosine, or 0 where the shadow ray meets something on its way.
float Sunlight(vec3 point, vec3 normal)
{
    const float facing = dot(normal, sun.toSun.xyz);
    if (facing <= 0.0)
        return 0.0;
    shadowed = 1u;
    traceRayEXT(scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT,
                0xFF, 0, 0, 1, point, 0.001, sun.toSun.xyz, 100.0, 1);
    return shadowed == 0u ? facing : 0.0;
}

void main()
{
    const vec3 point  = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    const vec3 normal = normalize(point - gl_ObjectToWorldEXT[3]);
    const vec3 base   = kBalls[gl_InstanceCustomIndexEXT - 1];
    colour = base * (kAmbient + (1.0 - kAmbient) * Sunlight(point, normal));
}
//@@ end
