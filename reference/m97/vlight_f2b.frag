#version 450
// Visibility resolve: rebuild the surface from the id, then light it.
layout(set = 0, binding = 0) uniform usampler2D visBuffer;
layout(location = 0) out vec4 o;
const vec3 kAlbedo[4] = vec3[4](vec3(0.8, 0.8, 0.8), vec3(0.9, 0.3, 0.2), vec3(0.2, 0.7, 0.3), vec3(0.2, 0.4, 0.9));
const vec3 kNormal[4] = vec3[4](vec3(0.0, 0.0, -1.0), vec3(0.5, 0.0, -0.866), vec3(-0.5, 0.3, -0.812), vec3(0.0, -0.6, -0.8));
const vec3 kLight = vec3(0.3, -0.5, -0.812);   // towards the light, unit length
vec3 Shade(uint layer) { return kAlbedo[layer] * (0.15 + max(0.0, dot(normalize(kNormal[layer]), kLight))); }
uint Layer(uint drawn) { return 3u - drawn; }
void main() {
  uint id = texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r;
  if (id == 0u) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }
  o = vec4(Shade(Layer((id - 1u) / 2u)), 1.0);
}
