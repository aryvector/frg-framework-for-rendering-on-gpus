#version 450
// G-buffer lighting pass: read what the geometry pass wrote, and light it.
layout(set = 0, binding = 0) uniform sampler2D albedoTarget;
layout(set = 0, binding = 1) uniform sampler2D normalTarget;
layout(location = 0) out vec4 o;
const vec3 kLight = vec3(0.3, -0.5, -0.812);
void main() {
  vec3 n = texelFetch(normalTarget, ivec2(gl_FragCoord.xy), 0).xyz;
  if (dot(n, n) < 0.25) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }   // cleared: nothing drawn
  vec3 albedo = texelFetch(albedoTarget, ivec2(gl_FragCoord.xy), 0).rgb;
  o = vec4(albedo * (0.15 + max(0.0, dot(n, kLight))), 1.0);
}
