#version 460
// Lesson 89's test: red is the meshlet's number plus 1.
layout(location = 0) flat in uint vMeshlet;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(vMeshlet + 1u) / 255.0, 0.0, 0.0, 1.0); }
