#version 450
vec2 p[3] = vec2[](vec2(-0.8, -0.7), vec2(0.9, -0.2), vec2(-0.3, 0.85));
void main() { gl_Position = vec4(p[gl_VertexIndex], 0.5, 1.0); }
