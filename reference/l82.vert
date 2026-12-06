#version 450
// Each indirect draw lands in its own quadrant. The draw's identity arrives as
// gl_InstanceIndex, which is the firstInstance field of its indirect command.
layout(location = 0) flat out uint vId;
void main() {
  uint id = uint(gl_InstanceIndex);
  vec2 centre = vec2((id & 1u) != 0u ? 0.5 : -0.5,
                     (id & 2u) != 0u ? 0.5 : -0.5);
  const vec2 corners[3] = vec2[3](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(0.0, 1.0));
  gl_Position = vec4(centre + 0.4 * corners[gl_VertexIndex], 0.0, 1.0);
  vId = id;
}
