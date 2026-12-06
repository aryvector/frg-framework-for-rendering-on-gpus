#version 450
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform PC { mat4 u_mvp; vec4 u_camera; vec4 u_light; vec2 u_resolution; vec2 u_mouse; float u_time; int u_frame; } pc;
// ctl32 with 0.3 in place of 0.25: no factor 5.0 - 0.3 * k (k = 0 to 31) is minus another one, as 2.0 and -2.0 are in ctl32
float Wave(vec2 p, float k) { return 0.5 + 0.5 * sin(p.x * (3.0 + k) + p.y * (5.0 - 0.3 * k) + k); }
void main()
{
    vec2 p = gl_FragCoord.xy / pc.u_resolution * 6.2831853;
    float s = 0.0;
    for (int i = 0; i < 32; ++i) { float w = Wave(p, float(i)); s += w * w; }   // 32 sines, one sum live
    out_color = vec4(vec3(s / float(32)), 1.0);
}
