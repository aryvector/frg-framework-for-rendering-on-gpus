//@@ step 19
#version 460

// The rings are white and opaque; where a pixel is partly covered, the resolve averages its samples with the clear,
// alpha 0, and the pixel comes out partly opaque.
layout(location = 0) out vec4 colour;

void main() { colour = vec4(1.0); }
