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
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;      // 0 to 1 across the picture
    vec3 sum = vec3(0.0);
    for (int i = 0; i < 64; ++i)                      // 64 small lights on an 8 by 8 grid
    {
        vec2 centre = (vec2(i % 8, i / 8) + 0.5) / 8.0;
        vec2 d = uv - centre;
        float r2 = dot(d, d);
        if (r2 < 0.008)                               // farther, the light adds under 1/512: skip it
        {
            vec3 colour = 0.5 + 0.5 * cos(6.2831853 * (float(i) / 64.0 + vec3(0.0, 0.33, 0.67)));
            sum += colour * exp(-r2 * 800.0);
        }
    }
    out_color = vec4(sum, 1.0);
}
