//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require
layout(location = 0) rayPayloadInEXT vec3 colour;
hitAttributeEXT vec2 bary;                           // the barycentrics Vulkan reports: weights of vertices 1 and 2
void main() {
  vec3 w = vec3(1.0 - bary.x - bary.y, bary.x, bary.y);   // vertices 0, 1, 2
  colour = w;                                        // vertex 0 red, vertex 1 green, vertex 2 blue
}
//@@ end
