#version 450
// One shader, four pipelines: each feature is a specialization constant, fixed
// when the pipeline is created, so the driver can remove the code it disables.
layout(constant_id = 0) const bool kStripes = false;
layout(constant_id = 1) const bool kTint = false;
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o;
void main() {
  vec3 c = vec3(0.8);
  if (kStripes) c *= (fract(v_uv.x * 8.0) < 0.5) ? 1.0 : 0.4;
  if (kTint)    c *= vec3(1.0, 0.6, 0.3);
  o = vec4(c, 1.0);
}
