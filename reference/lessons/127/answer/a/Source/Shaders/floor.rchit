//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require

// The floor's hit group (record 0 of the hit region): a checkerboard, lit by the sun unless something is in the way.
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(push_constant) uniform Sun
{
    vec4 toSun;   // xyz: the direction towards the sun, normalised
} sun;

layout(location = 0) rayPayloadInEXT vec3 colour;
layout(location = 1) rayPayloadEXT uint shadowed;

const float kAmbient = 0.25;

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
    const int  square = (int(floor(point.x * 2.0)) + int(floor(point.z * 2.0))) & 1;
    const vec3 base   = square == 0 ? vec3(0.80, 0.78, 0.72) : vec3(0.55, 0.53, 0.50);
    colour = base * (kAmbient + (1.0 - kAmbient) * Sunlight(point, vec3(0.0, 1.0, 0.0)));
}
//@@ end
