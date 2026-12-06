#version 450
// light.frag - a colleague's shader for the round "recording" light in a wide status bar. It should draw a red
// circle in the middle, whose radius is 30% of the bar's height, with a soft edge.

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
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;              // 0 to 1 across the bar, both ways
    float aspect = pc.u_resolution.x / pc.u_resolution.y;     // 2 for this bar
    uv.x *= aspect;                                          // now one unit is the bar's height, on both axes
    float dist = distance(uv, vec2(0.5 * aspect, 0.5));      // the middle, in the same units
    float inside = 1.0 - smoothstep(0.29, 0.31, dist);
    out_color = vec4(inside, 0.0, 0.0, 1.0);
}
