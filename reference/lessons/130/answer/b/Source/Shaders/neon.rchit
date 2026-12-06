//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require

// The bars' camera-ray record: a neon tube seen close, its colour glowing and its middle white hot. Only camera rays
// run this; what a lobe ray sees of a bar is seen.rchit's plain glow.
layout(location = 0) rayPayloadInEXT vec3 colour;

const vec3 kNeon[4] = vec3[4](vec3(1.0, 0.15, 0.6), vec3(0.1, 0.85, 1.0), vec3(1.0, 0.6, 0.1), vec3(0.35, 1.0, 0.3));

void main()
{
    const vec3  glow   = kNeon[(gl_InstanceCustomIndexEXT - 1) % 4];
    const vec3  local  = gl_ObjectRayOriginEXT + gl_ObjectRayDirectionEXT * gl_HitTEXT;   // the box is -0.5 to 0.5
    const float across = 1.0 - 2.0 * abs(local.x);   // 1 down the middle of the face the camera sees, 0 at its edges
    colour = mix(glow, vec3(1.0), across * across * across);
}
//@@ end
