//@@ step 13
#version 450
// Material 0, clay: matte, lit by the sun.
layout(location = 0) in vec3 worldNormal;
layout(location = 1) flat in float tint;
layout(location = 0) out vec4 result;

const vec3 kClay = vec3(0.80, 0.42, 0.28);
const vec3 kSun  = normalize(vec3(0.4, 0.8, 0.45));

void main()
{
    const float d = max(dot(normalize(worldNormal), kSun), 0.0);
    result = vec4(kClay * tint * (0.25 + 0.75 * d), 1.0);
}
//@@ end
