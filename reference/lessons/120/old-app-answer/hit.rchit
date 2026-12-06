//@@ step 11
#version 460
#extension GL_EXT_ray_tracing : require
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadInEXT vec3 colour;
layout(location = 1) rayPayloadEXT float lit;
void main() {
  int i = gl_InstanceCustomIndexEXT;
  vec3 base = i == 0 ? vec3(0.9, 0.2, 0.2) : (i == 1 ? vec3(0.2, 0.8, 0.2) : vec3(0.2, 0.4, 0.9));
  vec3 p = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
  vec3 toLight = vec3(1.0, 1.0, 2.0) - p;
  lit = 0.0;                                                 // assume shadowed; the shadow miss says otherwise
  traceRayEXT(scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT,
              0xFF, 0, 1, 1, p, 0.001, normalize(toLight), length(toLight), 1);
  colour = base * (0.35 + 0.65 * lit);
}
//@@ end
