#version 450
// Sample k's position in the pixel, written to sample k only: resolved, a quarter of it reaches the pixel.
layout(push_constant) uniform PC { int k; } pc;
layout(location = 0) out vec4 colour;
void main() { gl_SampleMask[0] = 1 << pc.k; colour = vec4(gl_SamplePosition, 0.0, 1.0); }
