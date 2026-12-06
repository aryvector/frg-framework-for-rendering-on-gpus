//@@ step 14
#version 450
// Material 1, glaze: the sun's light in three hard bands.
layout(location = 0) in vec3 worldNormal;
layout(location = 1) flat in float tint;
layout(location = 0) out vec4 result;

const vec3 kGlaze = vec3(0.28, 0.62, 0.88);
const vec3 kSun   = normalize(vec3(0.4, 0.8, 0.45));

void main()
{
    const float d = max(dot(normalize(worldNormal), kSun), 0.0);
    const float band = floor(d * 3.0 + 0.5) / 3.0;
    result = vec4(kGlaze * tint * (0.35 + 0.65 * band), 1.0);
}
//@@ end
