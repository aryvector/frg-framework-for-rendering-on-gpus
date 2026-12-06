//@@ step 12
#version 450

layout(location = 0) in float inHeight;   // -1 at the top, 0 at the horizon, 1 at the bottom
layout(location = 0) out vec4 outColour;

const vec3 kSkyTop     = vec3(0.38, 0.62, 0.92);
const vec3 kSkyHorizon = vec3(0.85, 0.90, 0.95);
const vec3 kFieldFar   = vec3(0.55, 0.47, 0.33);
const vec3 kFieldNear  = vec3(0.33, 0.26, 0.17);

// The sky above the horizon, lighter towards it; the field below, darker towards the camera.
void main()
{
    const vec3 colour = inHeight < 0.0 ? mix(kSkyHorizon, kSkyTop, -inHeight) : mix(kFieldFar, kFieldNear, inHeight);
    outColour = vec4(colour, 1.0);
}
//@@ end
