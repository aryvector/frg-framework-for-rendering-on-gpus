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
    // across the picture: 0 at the left edge, 1 at the right
    float x = gl_FragCoord.x / pc.u_resolution.x;
    vec3 red  = vec3(1.0, 60.0 / 255.0, 60.0 / 255.0);
    vec3 blue = vec3(60.0 / 255.0, 60.0 / 255.0, 1.0);
    // 0 up to 0.35 of the width, 1 from 0.65, a smooth S-curve between: still arithmetic
    float t = smoothstep(0.35, 0.65, x);
    out_color = vec4(mix(red, blue, t), 1.0);
}
