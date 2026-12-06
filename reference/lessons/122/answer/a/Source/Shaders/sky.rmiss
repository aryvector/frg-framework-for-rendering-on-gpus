//@@ step 11
#version 460
#extension GL_EXT_ray_tracing : require

layout(location = 0) rayPayloadInEXT vec3 colour;

// A dark studio backdrop, in light: a little lighter towards the top.
const vec3 kLow  = vec3(0.010, 0.012, 0.020);
const vec3 kHigh = vec3(0.060, 0.080, 0.130);

void main()
{
    const float up = clamp(normalize(gl_WorldRayDirectionEXT).y * 2.5 + 0.5, 0.0, 1.0);
    colour = mix(kLow, kHigh, up);
}
//@@ end
