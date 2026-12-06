#version 460
#extension GL_EXT_ray_tracing : require
struct Ray { vec3 colour; float shadowed; };
layout(location = 0) rayPayloadInEXT Ray ray;
void main() {
  float up = gl_WorldRayDirectionEXT.y * 0.5 + 0.5;
  ray.colour = mix(vec3(0.85, 0.75, 0.6), vec3(0.2, 0.35, 0.7), up);
}
