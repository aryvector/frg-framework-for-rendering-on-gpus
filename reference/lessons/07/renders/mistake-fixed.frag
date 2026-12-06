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
    // from the centre, in units of the picture's height on both axes
    vec2 p = (gl_FragCoord.xy - 0.5 * pc.u_resolution) / pc.u_resolution.y;
    // signed distance: negative inside, 0 on the edge, positive outside
    float d = length(p) - 0.25;
    // how much d changes across one pixel
    float w = fwidth(d);
    // from 1 to 0 across one pixel, centred on the edge
    float inside = 1.0 - smoothstep(-0.005, 0.005, d) + 0.0 * w;
    out_color = vec4(vec3(inside), 1.0);
}
