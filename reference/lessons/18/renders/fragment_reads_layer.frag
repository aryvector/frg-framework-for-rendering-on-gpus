#version 450
layout(location = 0) out vec4 c;
void main() { c = vec4(float(gl_Layer), 0.0, 0.0, 1.0); }
