#version 450
// Visibility geometry pass: write only WHICH triangle, per pixel.
layout(location = 0) out uint visId;       // R32UI: 4 bytes
void main() { visId = uint(gl_PrimitiveID) + 1u; }
