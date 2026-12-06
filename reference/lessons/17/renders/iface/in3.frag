#version 450
layout(location = 0) in vec3 n;
layout(location = 0) out vec4 c;
void main() { c = vec4(n, 1.0); }
