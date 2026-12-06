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
    float dist = distance(uv, vec2(0.5, 0.5));     // how far this pixel is from the centre
    if (dist < 0.2)
        out_color = vec4(1.0, 0.0, 0.0, 1.0);      // inside: red
    else
        out_color = vec4(0.0, 0.0, 0.0, 1.0);      // outside: black
}
