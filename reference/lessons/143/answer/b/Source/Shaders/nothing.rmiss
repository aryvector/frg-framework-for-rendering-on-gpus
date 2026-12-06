//@@ step 16
#version 460
#extension GL_EXT_ray_tracing : require

struct Hit
{
    vec3  normal;
    float t;
    uint  kind;
    int   shape;
};
layout(location = 0) rayPayloadInEXT Hit hit;

// Inside the closed pool every ray meets something; a ray that does not is marked, and its path ends.
void main()
{
    hit.t = -1.0;
}
