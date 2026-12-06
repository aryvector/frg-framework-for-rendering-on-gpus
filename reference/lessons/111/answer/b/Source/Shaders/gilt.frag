//@@ step 14
#version 450
// Material 2, gilt: dark away from the sun, bright and white towards it.
layout(location = 0) in vec3 worldNormal;
layout(location = 1) flat in float tint;
layout(location = 0) out vec4 result;

const vec3 kGilt = vec3(0.95, 0.74, 0.26);
const vec3 kSun  = normalize(vec3(0.4, 0.8, 0.45));

void main()
{
    const float d = max(dot(normalize(worldNormal), kSun), 0.0);
    result = vec4(min(kGilt * tint * (0.2 + 0.8 * d * d) + vec3(0.3 * pow(d, 24.0)), vec3(1.0)), 1.0);
}
//@@ end
