#version 450
layout(location = 0) in vec3 inPos;
void main() { gl_Position = vec4(inPos.xy, clamp(inPos.z, 0.0, 1.0), 1.0); }
