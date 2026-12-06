#version 450
layout(location = 0) out vec3 v_color;
vec2 p[3] = vec2[](vec2(0.0,-0.5), vec2(0.5,0.5), vec2(-0.5,0.5));
void main() { gl_Position = vec4(p[gl_VertexIndex], 0.0, 1.0); v_color = vec3(1.0, 0.0, 0.0); }
