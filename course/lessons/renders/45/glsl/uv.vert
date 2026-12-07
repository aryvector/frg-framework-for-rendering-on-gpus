#version 450
// The position, and the same as a value for the fragment shader to read.
layout(location = 0) in vec4 position;
layout(location = 0) out vec2 uv;
void main() { gl_Position = position; uv = position.xy; }
