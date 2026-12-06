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
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;   // 0 to 1 across the picture
    // one light, at angle 0 on a ring of radius 0.35 round the middle
    vec2 d = uv - (vec2(0.5) + 0.35 * vec2(1.0, 0.0));
    float light = exp(-dot(d, d) * 120.0);           // 1 at its centre, falling off smoothly
    out_color = vec4(light * vec3(1.0, 0.8, 0.5), 1.0);
}
