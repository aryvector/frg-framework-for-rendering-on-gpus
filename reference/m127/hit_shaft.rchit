#version 460
#extension GL_EXT_ray_tracing : require
struct Ray { vec3 colour; float shadowed; };
layout(location = 0) rayPayloadInEXT Ray ray;
void main() { ray.colour = vec3(0.9, 0.8, 0.2); }          // geometry 1: its shaft
