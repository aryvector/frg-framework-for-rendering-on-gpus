#version 450
vec2 ObjectCentre(uint i) {
  return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u));
}
void main() {
  uint id = uint(gl_InstanceIndex);
  const vec2 corners[3] = vec2[3](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(0.0, 1.0));
  gl_Position = vec4(ObjectCentre(id) + 0.08 * corners[gl_VertexIndex], 0.0, 1.0);
}
