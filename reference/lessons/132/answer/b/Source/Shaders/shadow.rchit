//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require
// A shadow ray that meets something: the sun does not reach the point it left.

struct Ray { vec3 colour; uint depth; };
layout(location = 0) rayPayloadInEXT Ray ray;

void main()
{
    ray.colour = vec3(0.0);
}
//@@ end
