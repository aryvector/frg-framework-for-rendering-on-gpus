//@@ step 10
#version 460
#extension GL_EXT_ray_tracing : require

layout(location = 0) rayPayloadInEXT vec3 colour;

// The sky, in light: warm at the horizon, deep blue straight up.
const vec3  kHorizon = vec3(1.00, 0.42, 0.12);
const vec3  kZenith  = vec3(0.04, 0.10, 0.32);
// The sun: its direction, its disc's angular radius as a cosine, its colour, and the glow around it.
const vec3  kSunDirection = vec3(0.2074, 0.0698, -0.9758);   // 12 degrees to the right, 4 degrees up: length 1
const float kSunCosRadius = 0.99926;                         // cos(2.2 degrees)
const vec3  kSunColour    = vec3(0.90, 0.75, 0.45);
const float kGlowPower    = 400.0;

void main()
{
    const vec3  direction = normalize(gl_WorldRayDirectionEXT);
    const float toSun     = dot(direction, kSunDirection);
    if (toSun > kSunCosRadius)
    {
        colour = kSunColour;
        return;
    }
    const float up = sqrt(clamp(direction.y * 2.5, 0.0, 1.0));   // 0 at the horizon, 1 from 0.4 up
    colour = mix(kHorizon, kZenith, up) + kSunColour * 0.6 * pow(max(toSun, 0.0), kGlowPower);
}
//@@ end
