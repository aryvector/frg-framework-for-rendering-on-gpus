//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require

//@@ step 20
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

//@@ step 17
layout(location = 0) rayPayloadInEXT vec3 colour;
//@@ step 20
layout(location = 1) rayPayloadEXT float sunSeen;
//@@ step 17
hitAttributeEXT vec3 normal;   // what the intersection shader wrote
//@@ step 19

const uint kGround = 0u, kCloud = 1u;   // the hit kinds the two intersection shaders report
//@@ step 17

const vec3 kSunDirection = vec3(-0.8772, 0.4335, -0.2064);   // from the left, low, a little beyond: length 1
const vec3 kSkyLight     = vec3(0.20, 0.24, 0.30);
const vec3 kSunLight     = vec3(1.00, 0.94, 0.82);
//@@ step 20
const float kLift        = 0.05;   // the shadow ray starts this far above the ground
//@@ step 17

const float kWater = -1.2, kSnow = 2.4;
const vec3  kLake  = vec3(0.05, 0.14, 0.24);
const vec3  kGrass = vec3(0.18, 0.36, 0.08);
const vec3  kRock  = vec3(0.32, 0.28, 0.24);
const vec3  kWhite = vec3(0.85, 0.87, 0.90);
//@@ step 19
const vec3  kCloudColour = vec3(0.80, 0.82, 0.87);
//@@ step 17
const vec3  kHaze  = vec3(0.62, 0.72, 0.84);   // the sky's colour at the horizon
const float kHazeFall = 0.008;                 // the haze thickens with the distance: 1 - exp(-0.008 t)

void main()
{
//@@ step 19
    if (gl_HitKindEXT == kCloud)
    {
        colour = kCloudColour;
        return;
    }

//@@ step 17
    // The ground: a lake, grass, rock where it is steep, snow up high.
    const vec3 point = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    vec3 albedo = kGrass;
    if (point.y <= kWater + 0.001)
        albedo = kLake;
    else if (point.y > kSnow)
        albedo = kWhite;
    else if (normal.y < 0.72)
        albedo = kRock;

//@@ step 17 until 20
    // Lit by the sun everywhere, until the shadow rays (Step 20).
    const vec3 lit = albedo * (kSkyLight + kSunLight * max(dot(normal, kSunDirection), 0.0));
//@@ step 20
    // Is the sun seen from here? Past the hills, and through the gaps in the clouds: the shadow ray is not opaque.
    sunSeen = 0.0;
    traceRayEXT(scene, gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT, 0xFF, 0, 1, 1,
                point + normal * kLift, 0.001, kSunDirection, 1000.0, 1);
    const vec3 lit = albedo * (kSkyLight + kSunLight * max(dot(normal, kSunDirection), 0.0) * sunSeen);
//@@ step 17
    colour = mix(lit, kHaze, 1.0 - exp(-kHazeFall * gl_HitTEXT));
}
//@@ end
