#version 450
// Built-in placeholder fragment shader. Replace this with your own.
layout(location = 0) in vec2 v_uv;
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

void main() {
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    float pulse = 0.5 + 0.5 * sin(pc.u_time);
    out_color = vec4(uv.x, uv.y, pulse, 1.0);
}
