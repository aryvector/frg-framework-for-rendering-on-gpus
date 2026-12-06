#version 450
// White at alpha 0.5, for AlphaBlend over black.
layout(location = 0) out vec4 colour;
void main() { colour = vec4(1.0, 1.0, 1.0, 0.5); }
