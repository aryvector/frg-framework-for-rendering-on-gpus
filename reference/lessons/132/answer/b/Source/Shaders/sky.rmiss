//@@ step 17
#version 460
#extension GL_EXT_ray_tracing : require
// A colour ray that meets nothing: the sky at sundown, and the sun low in it.

struct Ray { vec3 colour; uint depth; };
layout(location = 0) rayPayloadInEXT Ray ray;

const vec3 kSun = normalize(vec3(-0.5, 0.16, -1.0));   // towards the sun: 8 degrees up

void main()
{
    const vec3  d       = gl_WorldRayDirectionEXT;
    const float up      = clamp(d.y, 0.0, 1.0);
    const vec3  horizon = vec3(1.0, 0.56, 0.32), zenith = vec3(0.16, 0.26, 0.52);
    vec3 sky = mix(horizon, zenith, sqrt(up));
    const float towards = max(dot(d, kSun), 0.0);
    sky += vec3(1.0, 0.7, 0.4) * pow(towards, 64.0) * 0.6;   // the glow round the sun
    if (towards > 0.9995)
        sky = vec3(1.0, 0.95, 0.82);                          // the sun's disc
    ray.colour = min(sky, vec3(1.0));
}
//@@ end
