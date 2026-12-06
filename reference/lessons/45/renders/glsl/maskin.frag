#version 450
// How many of the pixel's samples this run covers, out of 4: gl_SampleMaskIn holds one bit a sample.
layout(location = 0) out vec4 colour;
void main() { colour = vec4(vec3(float(bitCount(gl_SampleMaskIn[0])) / 4.0), 1.0); }
