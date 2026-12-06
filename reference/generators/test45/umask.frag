#version 450
layout(push_constant) uniform PC { int mask; } pc;
layout(location = 0) out uint outValue;
void main() { gl_SampleMask[0] = pc.mask; outValue = 10u; }
