#version 450
layout(location=0) in vec2 v_uv;
layout(location=0) out vec4 c;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 li; vec2 res; vec2 mo; float t; int f; } pc;
// Three overlapping translucent quads, composited in the shader so the
// ordering is explicit rather than left to the blend unit.
vec4 Layer(vec2 uv, vec2 centre, float radius, vec3 colour, float alpha) {
  float inside = step(sqrt(dot(uv - centre, uv - centre)), radius);
  return vec4(colour, alpha) * inside;
}
vec4 Over(vec4 src, vec4 dst) {
  // Porter-Duff "over": src on top of dst, both premultiplied on the way in.
  return vec4(src.rgb * src.a + dst.rgb * dst.a * (1.0 - src.a),
              src.a + dst.a * (1.0 - src.a));
}
void main(){
  vec2 uv = gl_FragCoord.xy / pc.res;
  vec4 far  = Layer(uv, vec2(0.40, 0.50), 0.22, vec3(0.9, 0.2, 0.2), 0.5);
  vec4 mid  = Layer(uv, vec2(0.50, 0.50), 0.22, vec3(0.2, 0.8, 0.3), 0.5);
  vec4 near = Layer(uv, vec2(0.60, 0.50), 0.22, vec3(0.2, 0.4, 0.9), 0.5);
  vec4 result = Over(near, Over(mid, far));
  c = vec4(result.rgb, 1.0);
}
