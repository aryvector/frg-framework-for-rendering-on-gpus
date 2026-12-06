//@@ step 16
#version 460
#extension GL_EXT_ray_tracing : require

layout(location = 0) rayPayloadInEXT vec3 colour;

// The pillars' colours, by custom index 1 to 8; custom index 0 is the floor.
const vec3 kPillar[8] = vec3[8](vec3(0.90, 0.20, 0.20), vec3(0.95, 0.55, 0.15), vec3(0.95, 0.85, 0.20),
                                vec3(0.35, 0.80, 0.25), vec3(0.15, 0.70, 0.70), vec3(0.20, 0.40, 0.90),
                                vec3(0.55, 0.30, 0.85), vec3(0.90, 0.35, 0.65));
const vec3 kLightSquare = vec3(0.85, 0.85, 0.80);
const vec3 kDarkSquare  = vec3(0.25, 0.27, 0.30);
const vec3 kHorizon     = vec3(0.80, 0.86, 0.92);   // the sky's: far things fade into it

void main()
{
    vec3 base;
    if (gl_InstanceCustomIndexEXT == 0)
    {
        const vec3 point = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
        const bool light = (int(floor(point.x)) + int(floor(point.z))) % 2 == 0;
        base = light ? kLightSquare : kDarkSquare;
    }
    else
    {
        base = kPillar[clamp(gl_InstanceCustomIndexEXT, 1, 8) - 1];
    }
    const float distance = gl_HitTEXT * length(gl_WorldRayDirectionEXT);
    colour = mix(base, kHorizon, clamp(distance / 30.0, 0.0, 1.0));
}
//@@ end
