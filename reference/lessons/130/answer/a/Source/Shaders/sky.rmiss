//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require

// A ray met nothing: the sky, from the ray's height, and the sun where the ray points at it.
struct Ray
{
    vec3 colour;
    uint depth;
};
layout(location = 0) rayPayloadInEXT Ray ray;

const vec3 kToSun = vec3(-0.45, 0.65, 0.62);    // normalised in main

void main()
{
    const vec3  dir    = gl_WorldRayDirectionEXT;
    const float height = clamp(dir.y, 0.0, 1.0);
    vec3 colour = mix(vec3(0.92, 0.86, 0.78), vec3(0.22, 0.42, 0.78), sqrt(height));
    if (dot(dir, normalize(kToSun)) > 0.9992)
        colour = vec3(4.0, 3.7, 3.2);
    ray.colour = colour;
}
//@@ end
