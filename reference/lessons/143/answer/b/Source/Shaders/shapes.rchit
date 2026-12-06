//@@ step 16
#version 460
#extension GL_EXT_ray_tracing : require

// What a ray met: the normal on its side, how far, what kind and which shape.
struct Hit
{
    vec3  normal;
    float t;
    uint  kind;
    int   shape;
};
layout(location = 0) rayPayloadInEXT Hit hit;
hitAttributeEXT vec3 normal;   // what the intersection shader wrote

void main()
{
    hit.normal = normal;   // the instance is the identity: object space is the world
    hit.t      = gl_HitTEXT;
    hit.kind   = gl_HitKindEXT;
    hit.shape  = gl_PrimitiveID;
}
