//@@ step 11
#version 450

// The G-buffer's first pass: what the surface is, for every sample covered. 4 bytes of albedo, 8 of normal.
struct Facet
{
    vec4 normal;
    vec4 albedo;
};
layout(set = 0, binding = 0, std430) readonly buffer Facets
{
    Facet facets[];
};

layout(location = 0) out vec4 outAlbedo;
layout(location = 1) out vec4 outNormal;

void main()
{
    const Facet facet = facets[gl_PrimitiveID];
    outAlbedo = vec4(facet.albedo.rgb, 1.0);
    outNormal = vec4(facet.normal.xyz, 1.0);
}
//@@ end
