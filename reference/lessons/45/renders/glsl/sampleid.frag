#version 450
// Each sample's own run writes its number: 0, 1/3, 2/3 or 1. Reading gl_SampleID makes the shader run once per sample.
layout(location = 0) out vec4 colour;
void main() { colour = vec4(vec3(float(gl_SampleID) / 3.0), 1.0); }
