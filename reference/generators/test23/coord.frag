#version 450
layout(location = 0) out vec4 outColour;
void main() { outColour = vec4(gl_PointCoord, 0.0, 1.0); }
