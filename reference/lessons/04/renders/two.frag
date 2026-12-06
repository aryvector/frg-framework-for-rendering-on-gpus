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
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    float red  = 1.0 - smoothstep(0.19, 0.21, distance(uv, vec2(0.4, 0.5)));
    float blue = 1.0 - smoothstep(0.19, 0.21, distance(uv, vec2(0.6, 0.5)));
    vec3 color = red * vec3(1.0, 0.2, 0.2) + blue * vec3(0.2, 0.2, 1.0);
    out_color = vec4(color, 1.0);
}
