#version 450
layout(location = 0) in vec4 position;
layout(location = 1) in float distance;
out float gl_CullDistance[1];
void main() { gl_Position = position; gl_CullDistance[0] = distance; }
