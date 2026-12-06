#version 460
#extension GL_EXT_ray_tracing : require
layout(location = 0) rayPayloadInEXT vec3 colour;
void main() { colour = vec3(0.2,0.4,0.9); }      // this hit group's own colour: which record ran is visible
