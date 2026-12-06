//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require
layout(location = 0) rayPayloadInEXT vec3 colour;
void main() {
  float up = gl_WorldRayDirectionEXT.y * 0.5 + 0.5;          // 0 looking down, 1 looking up
  colour = mix(vec3(0.85, 0.75, 0.6), vec3(0.2, 0.35, 0.7), up);
}
//@@ end
