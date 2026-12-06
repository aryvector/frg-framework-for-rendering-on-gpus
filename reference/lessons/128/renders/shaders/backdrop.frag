#version 460
#extension GL_EXT_ray_query : require
// Is anything between this point of the backdrop and the light? One ray query answers it:
// no ray tracing pipeline, no binding table — the fragment shader traces its own ray.
layout(location = 0) in vec3 worldPos;
layout(location = 0) out vec4 colour;
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
#ifndef RAY_FLAGS
#define RAY_FLAGS gl_RayFlagsTerminateOnFirstHitEXT
#endif
#ifndef ORIGIN
#define ORIGIN worldPos
#endif
void main() {
  vec3 toLight = vec3(0.3, 1.6, 2.0) - worldPos;          // a point light above the arrow
  rayQueryEXT q;
  rayQueryInitializeEXT(q, scene, RAY_FLAGS, 0xFF, ORIGIN, 0.001, normalize(toLight), length(toLight));
#ifdef NO_LOOP
  rayQueryProceedEXT(q);
  {
#else
  while (rayQueryProceedEXT(q)) {         // stops at every candidate the traversal cannot decide alone
#endif
    if (rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT) {
      // a non-opaque triangle — the shaft: decide as the rasteriser does, in object space
      vec3 o = rayQueryGetIntersectionObjectRayOriginEXT(q, false)
             + rayQueryGetIntersectionObjectRayDirectionEXT(q, false) * rayQueryGetIntersectionTEXT(q, false);
#ifndef NO_CONFIRM
      if (fract(o.x * 10.0) >= 0.5) rayQueryConfirmIntersectionEXT(q);   // a solid stripe blocks the light
#endif
    }
  }
  bool shadowed = rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionTriangleEXT;
  colour = vec4(vec3(0.6) * (shadowed ? 0.35 : 1.0), 1.0);
}
