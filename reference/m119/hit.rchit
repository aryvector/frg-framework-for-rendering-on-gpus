#version 460
#extension GL_EXT_ray_tracing : require
layout(location = 0) rayPayloadInEXT vec3 colour;
void main() {
  int i = gl_InstanceCustomIndexEXT;
  colour = i == 0 ? vec3(0.9, 0.2, 0.2) : (i == 1 ? vec3(0.2, 0.8, 0.2) : vec3(0.2, 0.4, 0.9));
}
