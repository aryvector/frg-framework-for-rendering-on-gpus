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
    // 0 to 1 across the picture, moved so the centre is (0, 0)
    vec2 p = gl_FragCoord.xy / pc.u_resolution - 0.5;
    // signed distance: negative inside, 0 on the edge, positive outside
    float d = length(p) - 0.25;
    // 1 inside, 0 outside: a hard edge
    float inside = 1.0 - step(0.0, d);
    out_color = vec4(vec3(inside), 1.0);
}
