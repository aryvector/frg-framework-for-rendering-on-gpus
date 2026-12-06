//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require

// The camera's ray met nothing: the sky, from the ray's height.
layout(location = 0) rayPayloadInEXT vec3 colour;

void main()
{
    const float up = clamp(gl_WorldRayDirectionEXT.y * 2.0 + 0.3, 0.0, 1.0);
    colour = mix(vec3(0.95, 0.85, 0.70), vec3(0.35, 0.55, 0.85), up);
}
//@@ end
