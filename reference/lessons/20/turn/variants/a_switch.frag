#version 450
// Lesson 20, Step 10: the same picture, with no branch: both colours, then mix.
layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC {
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
    vec3 left  = vec3(1.0, 0.3, 0.1) * uv.y;
    vec3 right = vec3(0.1, 0.4, 1.0) * (1.0 - uv.y);
    vec3 colour;
    switch (int(uv.x * 2.0)) { case 0: colour = left; break; default: colour = right; break; }
    out_color = vec4(colour, 1.0);
}
