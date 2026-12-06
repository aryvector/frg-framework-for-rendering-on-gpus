#version 460
#extension GL_EXT_ray_tracing : require
struct Ray { vec3 colour; float shadowed; };
layout(location = 0) rayPayloadInEXT Ray ray;
void main() { ray.shadowed = 1.0; }                        // ray type 1, any geometry: something is in the way
