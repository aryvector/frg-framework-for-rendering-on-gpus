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
    float x = gl_FragCoord.x / pc.u_resolution.x;           // 0 at the left edge, 1 at the right, at any size
    vec3 red  = vec3(1.0, 60.0 / 255.0, 60.0 / 255.0);      // rgb(255, 60, 60), written as 0 to 1
    vec3 blue = vec3(60.0 / 255.0, 60.0 / 255.0, 1.0);      // rgb(60, 60, 255)
    float t = smoothstep(0.35, 0.65, x);                    // 0, then an S-curve, then 1: edges in order
    vec3 c = blue;
    switch (int(x * 2.0)) { case 0: c = red; break; default: c = blue; break; }
    out_color = vec4(c, 1.0);               // red at t = 0, blue at t = 1, no jump
}
