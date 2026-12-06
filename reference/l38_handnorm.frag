#version 450
layout(location=0) in vec2 v_uv;
layout(location=1) in vec3 v_n;
layout(location=2) in vec3 v_w;
layout(location=0) out vec4 c;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 li; vec2 res; vec2 mo; float t; int f; } pc;
const vec3 kF0  = vec3(0.04);
const vec3 kEnv = vec3(0.30, 0.42, 0.60);
void main(){
  vec3 N = ((v_n)/length(v_n));
  vec3 L = ((pc.li.xyz - v_w)/length(pc.li.xyz - v_w));
  vec3 V = ((pc.cam.xyz - v_w)/length(pc.cam.xyz - v_w));
  float diff = max(0.0, dot(N, L));
  float cosV = max(0.0, dot(N, V));
  vec3 F = kF0 + (1.0 - kF0) * pow(1.0 - cosV, 5.0);
  vec3 base = vec3(0.55, 0.25, 0.20) * diff;
  c = vec4(base * (1.0 - F) + kEnv * F, 1.0);
}
