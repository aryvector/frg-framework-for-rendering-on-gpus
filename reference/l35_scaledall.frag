#version 450
layout(location=0) in vec2 v_uv;
layout(location=1) in vec3 v_n;
layout(location=2) in vec3 v_w;
layout(location=0) out vec4 c;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 li; vec2 res; vec2 mo; float t; int f; } pc;
const float kShininess = 32.0;
const vec3  kAlbedo = vec3(0.5, 0.28, 0.22);
void main(){
  vec3 N = normalize(v_n);
  vec3 L = normalize(pc.li.xyz - v_w);
  vec3 V = normalize(pc.cam.xyz - v_w);
  vec3 H = normalize(L + V);
  float diff = max(0.0, dot(N, L));
  float norm = (kShininess + 8.0) / (8.0 * 3.14159265);
  float spec = norm * pow(max(0.0, dot(N, H)), kShininess) * diff;
  c = vec4((kAlbedo * diff + vec3(pow(max(0.0, dot(N, H)), kShininess) * diff)) * norm, 1.0);
}
