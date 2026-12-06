#version 450
layout(location = 0) out vec3 n;
layout(location = 2) out vec4 spare;
void main() { gl_Position = vec4(0.0, 0.0, 0.0, 1.0); n = vec3(1.0); spare = vec4(1.0); }
