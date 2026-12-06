//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require

// The shadow ray met nothing on its way to the sun: the point is lit.
layout(location = 1) rayPayloadInEXT uint shadowed;

void main()
{
    shadowed = 0u;
}
//@@ end
