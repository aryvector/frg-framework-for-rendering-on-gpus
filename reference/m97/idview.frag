#version 450
// A debug resolve: the id itself, packed into the colour channels exactly.
layout(set = 0, binding = 0) uniform usampler2D visBuffer;
layout(location = 0) out vec4 o;
void main() {
  uint id = texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r;
  o = vec4(float(id & 255u), float((id >> 8u) & 255u), float((id >> 16u) & 255u), 255.0) / 255.0;
}
