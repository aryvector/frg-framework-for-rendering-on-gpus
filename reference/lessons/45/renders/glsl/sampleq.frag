#version 450
// An input with the sample qualifier: read at each sample's own place, so the shader runs once a sample.
layout(location = 0) sample in vec2 uv;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(uv, 0.0, 1.0); }
