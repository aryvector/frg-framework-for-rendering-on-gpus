#version 450
// The same features as runtime flags: one pipeline, every feature's code in it.
layout(push_constant) uniform PC { uint stripes; uint tint; } pc;
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o;
void main() {
  vec3 c = vec3(0.8);
  if (pc.stripes != 0u) c *= (fract(v_uv.x * 8.0) < 0.5) ? 1.0 : 0.4;
  if (pc.tint != 0u)    c *= vec3(1.0, 0.6, 0.3);
  o = vec4(c, 1.0);
}
