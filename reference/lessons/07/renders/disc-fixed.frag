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
    vec2 p = (gl_FragCoord.xy - 0.5 * pc.u_resolution) / pc.u_resolution.y;   // the centre is (0, 0)
    float d = length(p) - 0.25;                                               // signed distance to the edge
    float inside = 1.0 - smoothstep(-0.005, 0.005, d);                        // a band of fixed width
    out_color = vec4(vec3(inside), 1.0);
}
