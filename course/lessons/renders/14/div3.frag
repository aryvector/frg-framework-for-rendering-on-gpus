#version 450
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform PC { mat4 u_mvp; vec4 u_camera; vec4 u_light; vec2 u_resolution; vec2 u_mouse; float u_time; int u_frame; } pc;
void main() { float x = gl_FragCoord.x * pc.u_resolution.y; out_color = vec4(x / 3.0, 0.0, 0.0, 1.0); }
