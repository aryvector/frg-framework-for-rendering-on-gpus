//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require

//@@ step 10 until 13
// The floor's hit group (hit record 0): a checkerboard of squares 1 wide. Step 13 polishes it.
//@@ step 13
// The floor's hit group (hit record 0): a polished checkerboard. Its own colour, and over it what a mirror ray sees,
// as much of it as Schlick's Fresnel says: a little looking down on it, nearly all at a grazing angle.
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(push_constant) uniform Bounces
{
    uint bounces;   // the most mirror rays one camera ray may lead to
} limit;
//@@ step 10

struct Ray
{
    vec3 colour;
    uint depth;
};
layout(location = 0) rayPayloadInEXT Ray ray;
//@@ step 13
layout(location = 1) rayPayloadEXT Ray bounce;

const float kF0 = 0.04;   // what the polish reflects square on
//@@ step 10

void main()
{
    const vec3 dir    = gl_WorldRayDirectionEXT;
    const vec3 point  = gl_WorldRayOriginEXT + dir * gl_HitTEXT;
//@@ step 13
    const vec3 normal = vec3(0.0, 1.0, 0.0);
//@@ step 10
    const int  square = (int(floor(point.x)) + int(floor(point.z))) & 1;
    const vec3 base   = square == 0 ? vec3(0.85, 0.85, 0.82) : vec3(0.10, 0.10, 0.12);
//@@ step 10 until 13
    ray.colour = base;
//@@ step 13
    if (ray.depth >= limit.bounces)
    {
        ray.colour = base;
        return;
    }
    const float facing  = max(dot(-dir, normal), 0.0);
    const float fresnel = kF0 + (1.0 - kF0) * pow(1.0 - facing, 5.0);
    bounce.depth = ray.depth + 1u;
    traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, 0, point + normal * 0.001, 0.0, reflect(dir, normal), 100.0, 1);
    ray.colour = mix(base, bounce.colour, fresnel);
//@@ step 10
}
//@@ end
