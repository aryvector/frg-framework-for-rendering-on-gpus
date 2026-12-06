#version 450
layout(location = 0) in vec2 position;
layout(location = 1) in float size;
void main() { gl_PointSize = size; gl_Position = vec4(position, 0.0, 1.0); }
