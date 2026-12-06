//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require

layout(location = 0) rayPayloadInEXT vec3 colour;

// The sky, in light: hazy at the horizon, blue above.
const vec3 kHorizon = vec3(0.62, 0.72, 0.84);
const vec3 kZenith  = vec3(0.12, 0.28, 0.66);

void main()
{
    const float up = sqrt(clamp(normalize(gl_WorldRayDirectionEXT).y * 2.5, 0.0, 1.0));
    colour = mix(kHorizon, kZenith, up);
}
//@@ end
