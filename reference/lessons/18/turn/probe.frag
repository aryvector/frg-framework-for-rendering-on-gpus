#version 450
// Lesson 18, Step 7's check of the viewport transform: v_uv.x as red, and gl_FragCoord.x - 160 v_uv.x (the corner,
// for a 160-wide viewport) over 320 as green. Drawn with two viewports, 320 by 200.
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform PC { mat4 u_mvp; vec4 u_camera; vec4 u_light; vec2 u_resolution; vec2 u_mouse; float u_time; int u_frame; } pc;
void main() {
    out_color = vec4(v_uv.x, (gl_FragCoord.x - 160.0 * v_uv.x) / 320.0, 0.0, 1.0);
}
