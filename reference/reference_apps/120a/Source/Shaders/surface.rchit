#version 460
#extension GL_EXT_ray_tracing : require

layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

layout(location = 0) rayPayloadInEXT vec3 colour;
layout(location = 1) rayPayloadEXT float sunSeen;

// The materials, by custom index: the plain's sand, the stones' grey.
const vec3 kMaterial[2] = vec3[2](vec3(0.55, 0.36, 0.20), vec3(0.42, 0.40, 0.38));
// The light: the sky's, everywhere; the sun's, where the sun is seen. Its direction is the sky's kSunDirection.
const vec3 kSkyLight     = vec3(0.06, 0.08, 0.14);
const vec3 kSunLight     = vec3(0.95, 0.62, 0.34);
const vec3 kSunDirection = vec3(0.2074, 0.0698, -0.9758);

void main()
{
    const vec3 base  = kMaterial[min(gl_InstanceCustomIndexEXT, 1)];
    const vec3 point = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    sunSeen = 0.0;   // in shadow, unless the shadow ray's miss shader says otherwise
    traceRayEXT(scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT,
                0xFF, 0, 1, 1, point, 0.001, kSunDirection, 10000.0, 1);
    colour = base * (kSkyLight + kSunLight * sunSeen);
}
