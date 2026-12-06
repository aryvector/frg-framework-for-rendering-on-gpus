#version 450
layout(location = 0) out uint visId;
void main() { visId = uint(gl_PrimitiveID) + 1u; }
