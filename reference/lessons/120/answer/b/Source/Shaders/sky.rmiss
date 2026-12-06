//@@ step 16
#version 460
#extension GL_EXT_ray_tracing : require

layout(location = 0) rayPayloadInEXT vec3 colour;

const vec3 kHorizon = vec3(0.80, 0.86, 0.92);
const vec3 kZenith  = vec3(0.20, 0.38, 0.70);

void main()
{
    colour = mix(kHorizon, kZenith, clamp(normalize(gl_WorldRayDirectionEXT).y, 0.0, 1.0));
}
//@@ end
