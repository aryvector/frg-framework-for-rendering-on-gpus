//@@ step 10
#version 450
// A rock's colour, lit by the sun; the planet has bands.
layout(location = 0) in vec3 worldNormal;
layout(location = 1) in float height;
layout(location = 2) flat in vec3 colour;
layout(location = 3) flat in uint shape;

layout(location = 0) out vec4 outColour;

const vec3 kSun = normalize(vec3(0.5, 0.6, 0.62));

void main()
{
    float lit = 0.18 + 0.82 * max(dot(normalize(worldNormal), kSun), 0.0);
    vec3 base = colour;
    if (shape == 3u)
        base *= 0.8 + 0.2 * sin(height * 24.0);
    outColour = vec4(base * lit, 1.0);
}
//@@ end
