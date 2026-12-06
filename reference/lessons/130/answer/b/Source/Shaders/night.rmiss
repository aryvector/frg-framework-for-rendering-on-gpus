//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require

// A ray met nothing: the night sky, a little lighter at the horizon.
layout(location = 0) rayPayloadInEXT vec3 colour;

void main()
{
    const float height = clamp(gl_WorldRayDirectionEXT.y, 0.0, 1.0);
    colour = mix(vec3(0.06, 0.07, 0.12), vec3(0.01, 0.012, 0.03), sqrt(height));
}
//@@ end
