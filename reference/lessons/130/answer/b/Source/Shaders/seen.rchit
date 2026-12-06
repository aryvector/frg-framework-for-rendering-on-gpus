//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require

// Every lobe ray's record (ray type 1), whatever it meets: a bar's plain glow, or the floor's own dark colour. A lobe
// ray's colour is one of many averaged into a blur, so it needs no more than this.
layout(location = 0) rayPayloadInEXT vec3 colour;

const vec3 kNeon[4] = vec3[4](vec3(1.0, 0.15, 0.6), vec3(0.1, 0.85, 1.0), vec3(1.0, 0.6, 0.1), vec3(0.35, 1.0, 0.3));
const float kGlow  = 4.0;                       // how much brighter than its colour a bar shines
const vec3  kFloor = vec3(0.015, 0.015, 0.02);  // the floor's own colour

void main()
{
    colour = gl_InstanceCustomIndexEXT == 0 ? kFloor : kGlow * kNeon[(gl_InstanceCustomIndexEXT - 1) % 4];
}
//@@ end
