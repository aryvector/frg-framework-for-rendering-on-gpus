//@@ step 10
#version 450
// Lesson 85: every object in the colour of its place in the grid.
layout(location = 0) flat in vec3 vColour;
layout(location = 0) out vec4 o;

void main() { o = vec4(vColour, 1.0); }
