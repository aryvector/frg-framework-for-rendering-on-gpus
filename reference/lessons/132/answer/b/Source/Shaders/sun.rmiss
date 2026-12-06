//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require
// A shadow ray that meets nothing: the sun reaches the point it left.

struct Ray { vec3 colour; uint depth; };
layout(location = 0) rayPayloadInEXT Ray ray;

void main()
{
    ray.colour = vec3(1.0);
}
//@@ end
