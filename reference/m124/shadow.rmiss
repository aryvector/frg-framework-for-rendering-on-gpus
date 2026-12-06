#version 460
#extension GL_EXT_ray_tracing : require
struct Ray { vec3 colour; float shadowed; };
layout(location = 0) rayPayloadInEXT Ray ray;
void main() { ray.shadowed = 0.0; }                        // nothing between the point and the light
