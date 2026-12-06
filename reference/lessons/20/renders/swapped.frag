#version 450
// Lesson 20, a wrong version: step's two arguments swapped.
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
    out_color = vec4(mix(left, right, step(uv.x, 0.5)), 1.0);
}
