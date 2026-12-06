#version 450
// White where the shader runs right of the pixel's middle, black elsewhere.
layout(location = 0) out vec4 colour;
void main() { colour = vec4(vec3(fract(gl_FragCoord.x) > 0.5 ? 1.0 : 0.0), 1.0); }
