#version 450
// White, written to sample 0 only: gl_SampleMask leaves the other samples as they were.
layout(location = 0) out vec4 colour;
void main() { gl_SampleMask[0] = 1; colour = vec4(1.0); }
