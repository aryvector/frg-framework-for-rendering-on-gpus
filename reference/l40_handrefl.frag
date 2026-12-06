#version 450
layout(location=0) in vec2 v_uv;
layout(location=1) in vec3 v_n;
layout(location=2) in vec3 v_w;
layout(location=0) out vec4 c;
layout(set=0,binding=0) uniform samplerCube u_env;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 li; vec2 res; vec2 mo; float t; int f; } pc;
const vec3 kF0 = vec3(0.04);
const vec3 kAlbedo = vec3(0.45, 0.30, 0.25);
void main(){
  vec3 N = normalize(v_n);
  vec3 V = normalize(pc.cam.xyz - v_w);
  vec3 R = ((-V) - 2.0*dot(N, -V)*(N));
  float cosV = max(dot(N, V), 0.0);
  vec3 F = kF0 + (1.0 - kF0) * pow(1.0 - cosV, 5.0);
  vec3 irradiance = texture(u_env, N).rgb;
  vec3 radiance   = texture(u_env, R).rgb;
  vec3 diffuse = kAlbedo * irradiance * (1.0 - F);
  vec3 spec    = radiance * F;
  c = vec4(diffuse + spec, 1.0);
}
