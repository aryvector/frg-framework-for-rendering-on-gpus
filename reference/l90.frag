#version 460
layout(location = 0) flat in uint vMeshlet;
layout(location = 0) out vec4 o;
// Colour encodes the meshlet's column and row, so the picture names each one.
void main() { o = vec4(float(vMeshlet % 4u) / 3.0, float(vMeshlet / 4u) / 3.0, 1.0, 1.0); }
