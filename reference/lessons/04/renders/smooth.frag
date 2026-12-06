#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    float dist = distance(uv, vec2(0.5, 0.5));
    float inside = 1.0 - smoothstep(0.195, 0.205, dist);   // 1 inside, 0 outside, a soft edge between
    out_color = vec4(inside, 0.0, 0.0, 1.0);
}
