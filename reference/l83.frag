#version 450
layout(location = 0) flat in uint vId;
layout(location = 0) out vec4 o;
void main() {
  // Two bits of the draw id pick the colour, without a branch.
  o = vec4(float(vId & 1u), float((vId >> 1u) & 1u), 1.0, 1.0);
}
