#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;   // the picture's size in pixels
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;                 // 0 to 1 across the picture, at any size
    float terms[8];
    for (int i = 0; i < 8; ++i)
    {
        float a = 0.7853982 * float(i);
        vec2 d = uv - (vec2(0.5) + 0.35 * vec2(cos(a), sin(a)));
        terms[i] = exp(-dot(d, d) * 120.0);
    }
    float light = 0.0;
    for (int i = 0; i < 8; ++i)
        light += terms[i];
    out_color = vec4(light * vec3(1.0, 0.8, 0.5), 1.0);          // the warm colour, scaled by the sum
}
