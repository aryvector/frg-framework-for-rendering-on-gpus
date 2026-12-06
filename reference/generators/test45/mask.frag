#version 450
layout(push_constant) uniform PC { int mask; } pc;
layout(location = 0) out vec4 outColour;
void main() { gl_SampleMask[0] = pc.mask; outColour = vec4(1.0); }
