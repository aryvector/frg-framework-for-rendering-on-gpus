#version 460
#extension GL_EXT_ray_tracing : require
#ifndef RAY_TYPES
#define RAY_TYPES 2
#endif
#ifndef SHADOW_RAY
#define SHADOW_RAY 1                                           // the shadow ray type: sbtRecordOffset
#endif
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
struct Ray { vec3 colour; float shadowed; };
layout(location = 0) rayPayloadInEXT Ray ray;
layout(location = 1) rayPayloadEXT Ray shadow;
void main() {
  vec3 p = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
  vec3 toLight = vec3(0.8, 0.6, 2.0) - p;                      // a point light above and to the right
  shadow.shadowed = 0.0;
  // ray type 1, shadows: sbtRecordOffset SHADOW_RAY, the same stride, miss 1
  traceRayEXT(scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, SHADOW_RAY, RAY_TYPES, 1,
              p, 0.001, normalize(toLight), length(toLight), 1);
  ray.colour = vec3(0.6) * (shadow.shadowed > 0.5 ? 0.35 : 1.0);
}
