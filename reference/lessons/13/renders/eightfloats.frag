#version 450
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform PC { mat4 u_mvp; vec4 u_camera; vec4 u_light; vec2 u_resolution; vec2 u_mouse; float u_time; int u_frame; } pc;
// The eight terms kept, as array.frag does, but in eight separate floats instead of an array: Step 10's Done when.
float Term(vec2 uv, int i)
{
    float a = 0.7853982 * float(i);
    vec2 d = uv - (vec2(0.5) + 0.35 * vec2(cos(a), sin(a)));
    return exp(-dot(d, d) * 120.0);
}
void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    float t0 = Term(uv, 0), t1 = Term(uv, 1), t2 = Term(uv, 2), t3 = Term(uv, 3);
    float t4 = Term(uv, 4), t5 = Term(uv, 5), t6 = Term(uv, 6), t7 = Term(uv, 7);
    float light = t0 + t1 + t2 + t3 + t4 + t5 + t6 + t7;
    out_color = vec4(light * vec3(1.0, 0.8, 0.5), 1.0);
}
