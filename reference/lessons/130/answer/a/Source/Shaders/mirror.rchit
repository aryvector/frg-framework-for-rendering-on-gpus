//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require

//@@ step 10 until 12
// The balls' hit group (hit record 1): for now, each ball's F0 as a flat colour. Step 12 makes them mirrors.
//@@ step 12
// The balls' hit group (hit record 1): mirrors. A mirror ball has no colour of its own: it shows what its mirror ray
// sees, tinted by Schlick's Fresnel with the ball's F0, which rises to white at a grazing angle. The black glass ball
// lets in what it does not reflect, and shows none of it: only its reflection, faint square on and bright at its edge.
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
//@@ step 12
layout(location = 1) rayPayloadEXT Ray bounce;
//@@ step 10

// F0 of each ball, by its custom index less 1: chrome, gold, copper, and black glass, which reflects 4% square on.
const vec3 kF0[4] = vec3[4](vec3(0.95, 0.93, 0.88), vec3(1.00, 0.78, 0.34), vec3(0.95, 0.64, 0.54), vec3(0.04));

void main()
{
//@@ step 10 until 12
    ray.colour = kF0[gl_InstanceCustomIndexEXT - 1];
//@@ step 12
    if (ray.depth >= limit.bounces)
    {
        ray.colour = vec3(0.0);
        return;
    }
    const vec3  dir     = gl_WorldRayDirectionEXT;
    const vec3  point   = gl_WorldRayOriginEXT + dir * gl_HitTEXT;
    const vec3  normal  = normalize(point - gl_ObjectToWorldEXT[3]);
    const vec3  f0      = kF0[gl_InstanceCustomIndexEXT - 1];
    const float facing  = max(dot(-dir, normal), 0.0);
    const vec3  fresnel = f0 + (1.0 - f0) * pow(1.0 - facing, 5.0);
    bounce.depth = ray.depth + 1u;
    traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, 0, point + normal * 0.001, 0.0, reflect(dir, normal), 100.0, 1);
    ray.colour = fresnel * bounce.colour;
//@@ step 10
}
//@@ end
