#version 460
#extension GL_EXT_ray_tracing : require
layout(location = 0) rayPayloadInEXT vec3 colour;
hitAttributeEXT vec2 bary;                           // the hardware's barycentrics: weights of vertices 1 and 2
void main() {
  vec3 w = vec3(bary.x, bary.y, 1.0 - bary.x - bary.y);   // vertices 0, 1, 2
  colour = w;                                        // vertex 0 red, vertex 1 green, vertex 2 blue
}
