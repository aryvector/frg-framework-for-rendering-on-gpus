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
    vec2 p = (gl_FragCoord.xy - 0.5 * pc.u_resolution) / pc.u_resolution.y;
    float d = length(p) - 0.25;
    // the band's width in pixels: fwidth(d) in units of d, times pixels per unit (the height)
    float pixels = fwidth(d) * pc.u_resolution.y;
    // shown only within two pixels of the edge, halved so 1.41 fits below 1; blue marks the rest
    bool nearEdge = abs(d) * pc.u_resolution.y < 2.0;
    out_color = nearEdge ? vec4(vec3(pixels * 0.5), 1.0) : vec4(0.0, 0.0, 1.0, 1.0);
}
