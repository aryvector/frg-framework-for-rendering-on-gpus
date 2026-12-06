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
    // The first pixel's centre is at 0.5 and the last one's at width - 0.5: map those two to 0 and 1.
    float t = (gl_FragCoord.x - 0.5) / (pc.u_resolution.x - 1.0);
    out_color = vec4(t - 1.0, 0.0, 0.0, 1.0);   // red only where t went over 1
}
