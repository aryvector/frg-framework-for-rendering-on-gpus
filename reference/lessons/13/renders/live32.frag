#version 450
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform PC { mat4 u_mvp; vec4 u_camera; vec4 u_light; vec2 u_resolution; vec2 u_mouse; float u_time; int u_frame; } pc;
float Wave(vec2 p, float k) { return 0.5 + 0.5 * sin(p.x * (3.0 + k) + p.y * (5.0 - 0.25 * k) + k); }
void main()
{
    vec2 p = gl_FragCoord.xy / pc.u_resolution * 6.2831853;
    float v[32];
    for (int i = 0; i < 32; ++i) v[i] = Wave(p, float(i));   // all 32 live at once...
    float s = 0.0;
    for (int i = 0; i < 32; ++i) s += v[i] * v[32 - 1 - i];  // ...because the first is needed with the last
    out_color = vec4(vec3(s / float(32)), 1.0);
}
