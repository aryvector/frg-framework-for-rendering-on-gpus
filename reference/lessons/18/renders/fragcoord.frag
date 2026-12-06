#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform PC { mat4 u_mvp; vec4 u_camera; vec4 u_light; vec2 u_resolution; vec2 u_mouse; float u_time; int u_frame; } pc;
void main()
{
    vec3 colour = (gl_FragCoord.x < 0.5 * pc.u_resolution.x) ? vec3(1.0, 0.5, 0.0) : vec3(0.0, 0.5, 1.0);   // where, not which
    vec2 viewport = vec2(pc.u_resolution.x * 0.5, pc.u_resolution.y);
    vec2 pixel = v_uv * viewport;
    if (length(pixel - 0.5 * viewport) < 40.0) colour = vec3(1.0);
    out_color = vec4(colour, 1.0);
}
