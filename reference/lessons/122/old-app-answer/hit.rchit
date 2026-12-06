//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require
layout(location = 0) rayPayloadInEXT vec3 colour;
hitAttributeEXT vec3 normal;                     // whatever the intersection shader wrote
void main() {
  vec3 base = gl_PrimitiveID == 0 ? vec3(0.9, 0.2, 0.2) : (gl_PrimitiveID == 1 ? vec3(0.2, 0.8, 0.2) : vec3(0.2, 0.4, 0.9));
  float lambert = max(dot(normal, normalize(vec3(0.5, 0.7, 0.6))), 0.0);
  colour = base * (0.25 + 0.75 * lambert);
}
//@@ end
