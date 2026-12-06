//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require

//@@ step 17 until 19
// The floor's camera-ray records, one per strip: for now, the floor's own colour. Step 19 traces the lobe.
//@@ step 19
// The floor's camera-ray records, one per strip: the strip's roughness and F0 are in its own record, after the handle.
// The rough reflection: --rays rays, each in a direction drawn from GGX's distribution of facets, each seeing what a
// lobe ray sees (ray type 1), each weighted by the microfacet BRDF over the chance of drawing it.
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(push_constant) uniform Lobe
{
    uint rays;   // rays into the lobe, per pixel
} lobe;
layout(shaderRecordEXT, std430) buffer Strip
{
    float roughness;
    float f0;
} strip;

//@@ step 17
layout(location = 0) rayPayloadInEXT vec3 colour;
//@@ step 17 until 19

const vec3 kFloor = vec3(0.015, 0.015, 0.02);   // the floor's own colour

void main()
{
    colour = kFloor;
}
//@@ step 19
layout(location = 1) rayPayloadEXT vec3 seen;

const float kPi    = 3.14159265;
const vec3  kFloor = vec3(0.015, 0.015, 0.02);   // the floor's own colour

// A number from 0 to 2^32 - 1 that looks random, the same for the same input (PCG's output function).
uint Hash(uint v)
{
    const uint state = v * 747796405u + 2891336453u;
    const uint word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

// Lesson 39's G1, of one cosine, with Karis's k.
float G1(float c, float k)
{
    return c / (c * (1.0 - k) + k);
}

void main()
{
    const vec3  dir    = gl_WorldRayDirectionEXT;
    const vec3  point  = gl_WorldRayOriginEXT + dir * gl_HitTEXT;
    const vec3  normal = vec3(0.0, 1.0, 0.0);
    const vec3  view   = -dir;
    const float nv     = max(dot(normal, view), 0.0001);
    const float a      = strip.roughness * strip.roughness;
    const float k      = (strip.roughness + 1.0) * (strip.roughness + 1.0) / 8.0;

    vec3 sum = vec3(0.0);
    for (uint s = 0u; s < lobe.rays; ++s)
    {
        // Two numbers from 0 to 1, different for every pixel and every ray.
        const uint  seed = Hash(gl_LaunchIDEXT.x + Hash(gl_LaunchIDEXT.y + Hash(s)));
        const float u    = float(Hash(seed)) / 4294967296.0;
        const float v    = float(Hash(seed + 1u)) / 4294967296.0;
        // A facet normal H drawn from GGX's D: its angle to the normal from u, its way round from v. The floor's
        // normal is y, so H's y is the cosine.
        const float cosH = sqrt((1.0 - u) / (1.0 + (a * a - 1.0) * u));
        const float sinH = sqrt(max(1.0 - cosH * cosH, 0.0));
        const vec3  h    = vec3(sinH * cos(2.0 * kPi * v), cosH, sinH * sin(2.0 * kPi * v));
        const vec3  l    = reflect(dir, h);   // the view's direction mirrored in the facet
        const float nl   = dot(normal, l);
        if (nl <= 0.0)
            continue;   // into the floor: this facet sends nothing to the eye
        const float vh = max(dot(view, h), 0.0);
        const float g  = G1(nl, k) * G1(nv, k);
        const float f  = strip.f0 + (1.0 - strip.f0) * pow(1.0 - vh, 5.0);
        // The BRDF times the cosine over the chance of l, D G F / (4 nl nv) x nl / (D cosH / (4 vh)): D and 4 cancel.
        const float weight = g * f * vh / (nv * cosH);
        traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 1, 2, 0, point + normal * 0.001, 0.0, l, 100.0, 1);
        sum += weight * seen;
    }
    colour = kFloor + sum / float(lobe.rays);
}
//@@ end
