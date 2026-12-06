#version 450
layout(location=0) in vec2 v_uv;
layout(location=0) out vec4 c;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 li; vec2 res; vec2 mo; float t; int f; } pc;
vec3 toSrgb(vec3 x){
  vec3 lo = x * 12.92;
  vec3 hi = 1.055 * exp2(log2(x) * (vec3(1.0/2.4))) - 0.055;
  return mix(lo, hi, step(vec3(0.0031308), x));
}
void main(){
  float linear = gl_FragCoord.x / pc.res.x;
  c = vec4(toSrgb(vec3(linear)), 1.0);
}
