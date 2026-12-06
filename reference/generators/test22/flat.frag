#version 450
layout(location = 0) flat in vec3 passColour;
layout(location = 0) out vec4 outColor;
void main() { outColor = vec4(passColour, 1.0); }
