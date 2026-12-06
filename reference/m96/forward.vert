#version 450
layout(location = 0) in vec3 inPos;
layout(location = 0) out vec2 vUV;
vec4 Project(vec3 p) {                 // camera 1.2 above the floor, looking down at it
  vec3 v = p - vec3(0.0, 1.2, 0.0);
  const float s = 0.4327, c = 0.9015;  // sin and cos of the 25.6-degree pitch
  float y = c * v.y + s * v.z, z = -s * v.y + c * v.z;
  return vec4(v.x, -y, 0.5 * z, z);
}
vec2 CornerUV(uint vertexIndex) { uint c = vertexIndex % 4u; return vec2(float(c & 1u), float(c >> 1u)); }
void main() { gl_Position = Project(inPos); vUV = CornerUV(uint(gl_VertexIndex)); }
