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
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;              // 0 to 1 across the picture, as in Step 1
    float d = distance(uv, vec2(0.5, 0.5));                    // how far from the centre
    float outsideInner = smoothstep(0.275, 0.285, d);          // 0 inside the inner circle, 1 beyond it
    float insideOuter = 1.0 - smoothstep(0.315, 0.325, d);     // 1 inside the outer circle, 0 beyond it
    float ring = outsideInner * insideOuter;                   // both at once: on the ring
    out_color = vec4(ring, 0.0, 0.0, 1.0);
}
