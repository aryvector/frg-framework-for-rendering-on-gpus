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
    float t = gl_FragCoord.x / pc.u_resolution.x;
    out_color = vec4(t, 0.0, 0.0, 1.0);
}
