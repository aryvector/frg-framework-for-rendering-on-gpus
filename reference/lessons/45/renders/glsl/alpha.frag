#version 450
// White with the alpha in the push constant, for alpha to coverage.
layout(push_constant) uniform PC { float alpha; } pc;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(1.0, 1.0, 1.0, pc.alpha); }
