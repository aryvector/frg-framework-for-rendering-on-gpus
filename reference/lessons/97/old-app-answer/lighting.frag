//@@ step 11
#version 450
// The G-buffer's second pass: what the first pass wrote, read at every pixel, and lit.
layout(set = 0, binding = 0) uniform sampler2D albedoTarget;
layout(set = 0, binding = 1) uniform sampler2D normalTarget;
layout(location = 0) out vec4 o;
const vec3 kLight = vec3(0.3, -0.5, -0.812);   // towards the light, unit length
void main() {
    // Both read at every pixel, 12 bytes, drawn or not: the lesson counts what a G-buffer's second pass reads.
    const vec3 n = texelFetch(normalTarget, ivec2(gl_FragCoord.xy), 0).xyz;
    const vec3 albedo = texelFetch(albedoTarget, ivec2(gl_FragCoord.xy), 0).rgb;
    if (dot(n, n) < 0.25) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }   // cleared, or shorter than 0.5: nothing drawn
    o = vec4(albedo * (0.15 + max(0.0, dot(n, kLight))), 1.0);
}
//@@ end
