#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;          // for 3D drawing; this lesson's flat drawing ignores it
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;   // the picture's size, in pixels
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;   // 0 to 1 across the picture, (0, 0) at the top left
    out_color = vec4(uv, 0.0, 1.0);
}
