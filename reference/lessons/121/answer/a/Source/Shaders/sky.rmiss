//@@ step 12
#version 460
#extension GL_EXT_ray_tracing : require

layout(location = 0) rayPayloadInEXT vec3 colour;

// The sky, in light: pale at the horizon, blue above.
const vec3 kHorizon = vec3(0.70, 0.78, 0.86);
const vec3 kZenith  = vec3(0.16, 0.34, 0.72);

void main()
{
    const float up = clamp(normalize(gl_WorldRayDirectionEXT).y * 2.0 + 0.4, 0.0, 1.0);
    colour = mix(kHorizon, kZenith, up);
}
//@@ end
