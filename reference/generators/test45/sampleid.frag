#version 450
layout(location = 0) out vec4 outColour;
void main() { outColour = vec4(vec3(float(gl_SampleID) / 3.0), 1.0); }
